#!/usr/bin/env python3
# SPDX-FileCopyrightText: 2026 iFarbod
#
# SPDX-License-Identifier: LicenseRef-Proprietary
"""Holds the results of `ib-bench` against the ones of `ib-bench-upstream`.

The two programs are the same benchmark suites under two harnesses: `ib::bench`, and upstream Google Benchmark
(see tools/bench/compare/README.md). This script compares what they report for every benchmark, judges the
difference by the thresholds of docs/bench-thresholds.json, and writes a report in Markdown and in JSON.

It runs the two programs itself, pinned to a CPU, benchmark by benchmark and one right after the other. Given
several builds of each program, which differ in where their code is, every pair of runs uses the next ones,
and the next of the places it is given for the stack of the benchmark functions. A benchmark that fails over
those pairs is run in `--confirm` more of them, and judged over all:

    compare.py --run --filter 'bench/*' --cpus 2 --stack-offsets 0,16,32,48 --confirm 8 --out report.md \\
        --ib-exe build/.../ib-bench build/.../ib-bench-pad16 build/.../ib-bench-pad32 build/.../ib-bench-pad48 \\
        --upstream-exe build/compare/ib-bench-upstream build/compare/ib-bench-upstream-pad16 ...

or it works on results that are there already, the k-th file of one program with the k-th of the other:

    compare.py --ib ib-1.json ib-2.json --upstream upstream-1.json upstream-2.json --out report.md

docs/BENCHMARKING.md has the method. `compare.py --self-test` checks the arithmetic of this file.
"""

import argparse
import fnmatch
import json
import math
import os
import re
import subprocess
import sys
import tempfile

HERE = os.path.dirname(os.path.abspath(__file__))
REPO = os.path.normpath(os.path.join(HERE, '..', '..'))
DEFAULT_THRESHOLDS = os.path.join(REPO, 'docs', 'bench-thresholds.json')

TO_NS = {'ns': 1.0, 'us': 1e3, 'ms': 1e6, 's': 1e9}

# the verdicts, in the order a report lists them
PASS, FAIL, DIVERGENCE, UNSTABLE, ERROR, MISSING = 'PASS', 'FAIL', 'DIVERGENCE', 'UNSTABLE', 'ERROR', 'MISSING'
VERDICTS = [PASS, FAIL, DIVERGENCE, UNSTABLE, ERROR, MISSING]


# MARK: statistics

def stats_of(times):
    """The statistics of the repetitions of one benchmark in one run, all in nanoseconds per iteration."""
    n = len(times)
    ordered = sorted(times)
    mid = n // 2
    median = ordered[mid] if n % 2 == 1 else (ordered[mid - 1] + ordered[mid]) / 2.0
    mean = sum(times) / n
    if n > 1:
        stddev = math.sqrt(sum((t - mean) ** 2 for t in times) / (n - 1))
        cv = stddev / mean if mean > 0 else 0.0
    else:
        # one repetition says nothing about how much the repetitions scatter
        stddev = None
        cv = None
    return {'n': n, 'median': median, 'mean': mean, 'stddev': stddev, 'cv': cv, 'min': ordered[0], 'max': ordered[-1]}


def is_quiet(stats, max_cv):
    """Whether the repetitions of a run hold still. One repetition cannot say, and is taken at its word."""
    return stats['cv'] is None or stats['cv'] <= max_cv


def middle(values):
    """The median of a list that is not empty."""
    ordered = sorted(values)
    mid = len(ordered) // 2
    return ordered[mid] if len(ordered) % 2 == 1 else (ordered[mid - 1] + ordered[mid]) / 2.0


def geomean(values):
    """The geometric mean of positive numbers: the mean that a ratio of two of them goes with."""
    return math.exp(sum(math.log(v) for v in values) / len(values))


def thread_count(name):
    """On how many threads a benchmark runs, which both programs put into its name."""
    found = re.search(r'/threads:(\d+)', name)
    return int(found.group(1)) if found else 1


# MARK: results

def load_results(path, metric):
    """One run of one program: its context, and for every benchmark the times of its repetitions or its error."""
    with open(path, encoding='utf-8') as f:
        doc = json.load(f)
    times = {}
    errors = {}
    order = []
    for entry in doc.get('benchmarks', []):
        if entry.get('run_type', 'iteration') != 'iteration':
            # the aggregates are computed here, the same way for both programs
            continue
        name = entry['name']
        if name not in times and name not in errors:
            order.append(name)
        if entry.get('error_occurred'):
            errors[name] = entry.get('error_message', '')
            continue
        times.setdefault(name, []).append(float(entry[metric]) * TO_NS[entry.get('time_unit', 'ns')])
    return {'path': path, 'context': doc.get('context', {}), 'times': times, 'errors': errors, 'order': order}


# MARK: thresholds

BUILTIN_THRESHOLDS = {
    'max_cv': 0.05,
    'bands': [
        {'below_ns': 50.0, 'max_abs_delta_ns': 2.0, 'max_ratio': 1.5},
        {'below_ns': 1000.0, 'min_ratio': 0.90, 'max_ratio': 1.10},
        {'min_ratio': 0.95, 'max_ratio': 1.05},
    ],
    'empty_benchmark': {'name': 'bench/empty', 'max_delta_ns': 2.0},
    'baseline': {'max_slowdown': 0.15, 'max_cv': 0.05},
    'divergences': [],
}


def load_thresholds(path):
    if path is None:
        path = DEFAULT_THRESHOLDS if os.path.exists(DEFAULT_THRESHOLDS) else None
    if path is None:
        return dict(BUILTIN_THRESHOLDS), None
    with open(path, encoding='utf-8') as f:
        loaded = json.load(f)
    res = dict(BUILTIN_THRESHOLDS)
    res.update({k: v for k, v in loaded.items() if not k.startswith('_')})
    return res, path


def band_for(thresholds, upstream_ns):
    """The threshold that holds for a workload that takes `upstream_ns` under upstream's harness."""
    for band in thresholds['bands']:
        if 'below_ns' not in band or upstream_ns < band['below_ns']:
            return band
    return thresholds['bands'][-1]


def judge_times(thresholds, ib_ns, upstream_ns):
    """Whether two times are close enough. Returns (ok, what the threshold was, in words)."""
    band = band_for(thresholds, upstream_ns)
    delta = ib_ns - upstream_ns
    ratio = ib_ns / upstream_ns if upstream_ns > 0 else math.inf
    if 'max_abs_delta_ns' in band:
        # the faster a workload, the less a ratio means: a cycle more or less is ten percent of a nanosecond
        ok = abs(delta) <= band['max_abs_delta_ns'] and ratio <= band['max_ratio']
        rule = '|delta| <= %g ns and ratio <= %g' % (band['max_abs_delta_ns'], band['max_ratio'])
    else:
        ok = band['min_ratio'] <= ratio <= band['max_ratio']
        rule = 'ratio in [%g, %g]' % (band['min_ratio'], band['max_ratio'])
    return ok, rule


def divergence_for(thresholds, name):
    for item in thresholds.get('divergences', []):
        if fnmatch.fnmatchcase(name, item['pattern']):
            return item['reason']
    return None


# MARK: comparing

def pairs_of(name, ib_runs, upstream_runs, thresholds):
    """The runs of the two programs for one benchmark, two by two.

    Run k of one program and run k of the other were made one right after the other, so whatever the machine
    was doing at the time, it was doing it to both. Holding a run of one against a run of the other from
    another time of the day compares the times of the day. A pair has the two medians, and whether they are
    close enough by the thresholds.
    """
    max_cv = thresholds['max_cv']
    pairs = []
    for a_run, b_run in zip(ib_runs, upstream_runs):
        a = stats_of(a_run['times'][name]) if name in a_run['times'] else None
        b = stats_of(b_run['times'][name]) if name in b_run['times'] else None
        if a is None and b is None:
            continue
        pair = {'ib': a, 'upstream': b, 'quiet': False, 'ratio': None, 'delta_ns': None, 'within': None}
        if a is not None and b is not None:
            pair['quiet'] = is_quiet(a, max_cv) and is_quiet(b, max_cv)
            pair['delta_ns'] = a['median'] - b['median']
            pair['ratio'] = a['median'] / b['median'] if b['median'] > 0 else math.inf
            pair['within'] = judge_times(thresholds, a['median'], b['median'])[0]
        pairs.append(pair)
    return pairs


def compare(ib_runs, upstream_runs, thresholds):
    """Every benchmark of either program with its verdict, in the order `ib-bench` ran them."""
    names = []
    seen = set()
    for run in list(ib_runs) + list(upstream_runs):
        for name in run['order']:
            if name not in seen:
                seen.add(name)
                names.append(name)

    rows = []
    for name in names:
        row = {'name': name, 'ib': None, 'upstream': None, 'delta_ns': None, 'ratio': None, 'rule': None,
               'note': None, 'within': None, 'pairs': pairs_of(name, ib_runs, upstream_runs, thresholds)}
        errors = [(side, run['errors'][name]) for side, runs in (('ib', ib_runs), ('upstream', upstream_runs))
                  for run in runs if name in run['errors']]
        on_ib = any(p['ib'] is not None for p in row['pairs'])
        on_upstream = any(p['upstream'] is not None for p in row['pairs'])
        if errors:
            row['verdict'] = ERROR
            row['note'] = '; '.join(sorted({'%s: %s' % e for e in errors}))
        elif not on_ib or not on_upstream:
            row['verdict'] = MISSING
            row['note'] = 'only in %s' % ('ib-bench' if on_ib else 'ib-bench-upstream')
        else:
            row['verdict'], row['note'] = judge(row, thresholds)
        rows.append(row)
    return rows


def judge(row, thresholds):
    """The verdict on a benchmark that both programs ran, and what there is to say about it."""
    max_cv = thresholds['max_cv']
    both = [p for p in row['pairs'] if p['ratio'] is not None]
    quiet = [p for p in both if p['quiet'] and p['ib']['median'] > 0 and p['upstream']['median'] > 0]
    if not quiet:
        return UNSTABLE, 'in no pair of runs do the repetitions of both programs hold still to %g%%' % (max_cv * 100)

    # The time of a program is the geometric mean over its pairs, and the ratio of the two times is then the
    # geometric mean of the ratios of the pairs. Where the pairs are the programs at different positions of
    # their code and of their stack, that is the ratio over the positions: what a position does to one program
    # in one pair, it does to the other program in another.
    for side in ('ib', 'upstream'):
        cvs = [p[side]['cv'] for p in quiet if p[side]['cv'] is not None]
        row[side] = {'time': geomean([p[side]['median'] for p in quiet]), 'cv': max(cvs) if cvs else None}
    row['ratio'] = row['ib']['time'] / row['upstream']['time']
    row['delta_ns'] = row['ib']['time'] - row['upstream']['time']
    ok, row['rule'] = judge_times(thresholds, row['ib']['time'], row['upstream']['time'])
    within = sum(1 for p in quiet if p['within'])
    row['within'] = '%d of %d' % (within, len(quiet))

    # Threads that contend for one object settle into one of several states, and which one is not up to the
    # harness. A run of such a benchmark that holds still has caught one of the states.
    threads = thread_count(row['name'])
    if threads > 1 and len(quiet) < len(both):
        return UNSTABLE, 'on %d threads, and in %d of %d pairs the repetitions scatter by more than %g%%' % (
            threads, len(both) - len(quiet), len(both), max_cv * 100)

    if ok:
        return PASS, None

    # Outside of the threshold over all pairs. That is a finding when every pair says so, and the same way.
    outside = [p for p in quiet if not p['within']]
    slower = sum(1 for p in outside if p['delta_ns'] > 0)
    if len(outside) == len(quiet) and slower in (0, len(outside)):
        reason = divergence_for(thresholds, row['name'])
        if reason is not None:
            return DIVERGENCE, reason
        return FAIL, None
    if within > 0:
        return UNSTABLE, 'outside of the threshold over all pairs, and within it in %s' % row['within']
    return UNSTABLE, 'outside of the threshold over all pairs: ib is the slower one in %d and the faster one in %d' % (
        slower, len(outside) - slower)


def check_empty(rows, thresholds):
    """The budget of the empty benchmark: what an iteration of the harness may cost on top of upstream's."""
    spec = thresholds.get('empty_benchmark')
    if not spec:
        return None
    for row in rows:
        if row['name'] == spec['name'] and row['delta_ns'] is not None:
            return {'name': spec['name'], 'delta_ns': row['delta_ns'], 'max_delta_ns': spec['max_delta_ns'],
                    'ok': row['delta_ns'] <= spec['max_delta_ns']}
    return None


def level_of(sets, max_cv):
    """What one program says a benchmark takes, from all of its runs: for a baseline.

    A run whose repetitions scatter is left out. The time is the geometric mean of the medians of the others,
    as in a comparison, and the lowest and the highest of them say how far apart the runs are.
    """
    quiet = [x for x in sets if is_quiet(x, max_cv) and x['median'] > 0]
    if not quiet:
        return None
    medians = [x['median'] for x in quiet]
    cvs = [x['cv'] for x in quiet if x['cv'] is not None]
    return {'time': geomean(medians), 'lo': min(medians), 'hi': max(medians),
            'cv': max(cvs) if cvs else None, 'runs': len(quiet), 'repetitions': sum(x['n'] for x in quiet)}


def levels_of_ib(rows, thresholds):
    res = {}
    for row in rows:
        sets = [p['ib'] for p in row['pairs'] if p['ib'] is not None]
        level = level_of(sets, thresholds['max_cv']) if sets else None
        if level is not None:
            res[row['name']] = level
    return res


def check_baseline(rows, baseline, thresholds):
    """The benchmarks of `ib-bench` that got slower than a stored session of the same machine. Advisory.

    A benchmark is listed when even the fastest of its runs is slower than the slowest run of the baseline by
    more than the limit. The runs of a session are apart by what the position of the code does, and by what
    the machine does, and neither is the library getting slower.
    """
    spec = thresholds['baseline']
    flagged = []
    for name, now in levels_of_ib(rows, thresholds).items():
        then = baseline.get('benchmarks', {}).get(name)
        if then is None:
            continue
        reference = then.get('hi_ns', then['time_ns'])
        if reference <= 0:
            continue
        slowdown = now['lo'] / reference - 1.0
        steady = now['cv'] is not None and now['cv'] <= spec['max_cv']
        if slowdown > spec['max_slowdown'] and steady:
            flagged.append({'name': name, 'baseline_ns': reference, 'now_ns': now['lo'], 'slowdown': slowdown})
    return flagged


# MARK: the reports

def fmt_time(ns):
    if ns is None:
        return ''
    if ns < 1e3:
        return '%.3g ns' % ns
    if ns < 1e6:
        return '%.4g us' % (ns / 1e3)
    if ns < 1e9:
        return '%.4g ms' % (ns / 1e6)
    return '%.4g s' % (ns / 1e9)


def fmt_cv(level):
    if level is None or level['cv'] is None:
        return ''
    return '%.1f%%' % (level['cv'] * 100)


def machine_line(context):
    caches = ', '.join('L%s %s %d KiB' % (c['level'], c['type'], c['size'] // 1024) for c in context.get('caches', []))
    cpu = context.get('cpu_name') or 'unknown CPU'
    return '%s, %s logical CPUs at %s MHz%s' % (cpu, context.get('num_cpus', '?'), context.get('mhz_per_cpu', '?'),
                                                 ('; ' + caches) if caches else '')


def summary_of(rows):
    """What a report says before its tables: how the ratios of all benchmarks lie around one."""
    ratios = sorted(r['ratio'] for r in rows if r['ratio'] is not None and r['ratio'] != math.inf)
    if not ratios:
        return None
    n = len(ratios)
    return {
        'benchmarks': n,
        'median_ratio': middle(ratios),
        'geometric_mean_ratio': geomean(ratios),
        'quartiles': [ratios[n // 4], ratios[(3 * n) // 4]],
        'within_2_percent': sum(1 for x in ratios if 0.98 <= x <= 1.02),
        'within_5_percent': sum(1 for x in ratios if 0.95 <= x <= 1.05),
        'ib_slower': sum(1 for x in ratios if x > 1.0),
        'ib_faster': sum(1 for x in ratios if x < 1.0),
    }


def is_apart(row):
    """Whether a benchmark that passed has a pair that would not have."""
    quiet = [p for p in row['pairs'] if p['ratio'] is not None and p['quiet']]
    return row['verdict'] == PASS and any(not p['within'] for p in quiet)


def markdown(rows, ib_runs, upstream_runs, thresholds, thresholds_path, protocol, empty, regressions, names):
    counts = {v: sum(1 for r in rows if r['verdict'] == v) for v in VERDICTS}
    ib_ctx = ib_runs[0]['context']
    up_ctx = upstream_runs[0]['context']
    a_name, b_name = names

    out = []
    out.append('# %s against %s' % (a_name, b_name))
    out.append('')
    out.append('The same benchmark suites in two programs. A row is one benchmark: the time of an iteration in')
    out.append('each program, and whether the two are close enough.')
    out.append('')
    out.append('The programs were run in pairs, one right after the other, and a pair has the median of the')
    out.append('repetitions of each. The time of a program is the geometric mean over the pairs, and the ratio is')
    out.append('the ratio of the two times: the geometric mean of the ratios of the pairs. A benchmark passes when')
    out.append('the two times are within the threshold. CV is the widest scatter of the repetitions in a run that')
    out.append('counted.')
    out.append('')
    out.append('| | |')
    out.append('| --- | --- |')
    out.append('| `%s` | %s, %s build |' % (a_name, ib_ctx.get('library_version', '?'),
                                           ib_ctx.get('library_build_type', '?')))
    out.append('| `%s` | %s, %s build |' % (b_name, up_ctx.get('library_version', '?'),
                                           up_ctx.get('library_build_type', '?')))
    out.append('| Machine | %s |' % machine_line(ib_ctx))
    out.append('| Date | %s |' % ib_ctx.get('date', '?'))
    for key, value in protocol:
        out.append('| %s | %s |' % (key, value))
    out.append('| Thresholds | %s |' % (os.path.relpath(thresholds_path, REPO).replace(os.sep, '/')
                                         if thresholds_path else 'built in'))
    out.append('')

    out.append('## Summary')
    out.append('')
    out.append('| Verdict | Benchmarks |')
    out.append('| --- | ---: |')
    for verdict in VERDICTS:
        if counts[verdict] or verdict in (PASS, FAIL):
            out.append('| %s | %d |' % (verdict, counts[verdict]))
    out.append('| all | %d |' % len(rows))
    out.append('')
    out.append('- PASS: over all pairs, the two times are within the threshold for a workload of that length.')
    out.append('- FAIL: they are outside of it, and so is every pair, on the same side. Nothing explains it.')
    out.append('- DIVERGENCE: the same, for a reason that docs/BENCHMARKING.md records.')
    out.append('- UNSTABLE: there is nothing to compare. No pair has repetitions that hold still to %g%% in both'
               % (thresholds['max_cv'] * 100))
    out.append('  programs, or the times are outside of the threshold and the pairs do not agree on it. The note')
    out.append('  of each says which.')
    out.append('')

    stats = summary_of(rows)
    if stats is not None:
        out.append('Over the %d benchmarks that have a ratio, the median of `%s` / `%s` is **%.3f** and the'
                   % (stats['benchmarks'], a_name, b_name, stats['median_ratio']))
        out.append('geometric mean %.3f. Half of them lie between %.3f and %.3f; %d are within 2%% of one and %d'
                   % (stats['geometric_mean_ratio'], stats['quartiles'][0], stats['quartiles'][1],
                      stats['within_2_percent'], stats['within_5_percent']))
        out.append('within 5%%. `%s` is the slower one in %d and the faster one in %d.'
                   % (a_name, stats['ib_slower'], stats['ib_faster']))
        out.append('')

    out.append('The thresholds, by how long the workload takes in `%s`:' % b_name)
    out.append('')
    previous = 0.0
    for band in thresholds['bands']:
        upper = band.get('below_ns')
        span = ('below %s' % fmt_time(upper)) if previous == 0.0 and upper else (
            '%s to %s' % (fmt_time(previous), fmt_time(upper)) if upper else 'from %s' % fmt_time(previous))
        if 'max_abs_delta_ns' in band:
            rule = 'the difference is at most %g ns, and the ratio at most %g' % (
                band['max_abs_delta_ns'], band['max_ratio'])
        else:
            rule = 'the ratio is between %g and %g' % (band['min_ratio'], band['max_ratio'])
        out.append('- %s: %s' % (span, rule))
        previous = upper or previous
    out.append('')

    if empty is not None:
        out.append('The empty benchmark, `%s`: an iteration costs %+.3f ns more than in `%s`. The budget is'
                   % (empty['name'], empty['delta_ns'], b_name))
        out.append('%g ns: **%s**.' % (empty['max_delta_ns'], 'within it' if empty['ok'] else 'over it'))
        out.append('')

    detail = '| Benchmark | %s | %s | delta | ratio | ratios of the pairs | Note |' % (a_name, b_name)
    for verdict, title in ((FAIL, 'Failures'), (DIVERGENCE, 'Recorded divergences'), (UNSTABLE, 'Unstable'),
                           (ERROR, 'Errors'), (MISSING, 'Missing on one side')):
        chosen = [r for r in rows if r['verdict'] == verdict]
        if not chosen:
            continue
        out.append('## %s' % title)
        out.append('')
        if verdict in (FAIL, DIVERGENCE, UNSTABLE):
            out.append('The ratios of the pairs are in the order the pairs were run. A star marks a pair that does')
            out.append('not count, because the repetitions of one of its runs scatter.')
            out.append('')
        out.append(detail)
        out.append('| --- | ---: | ---: | ---: | ---: | --- | --- |')
        for r in chosen:
            out.append(table_row(r, detail=True))
        out.append('')

    apart = [r for r in rows if is_apart(r)]
    if apart:
        out.append('## Within the threshold over all pairs, and not in every pair')
        out.append('')
        out.append('These %d passed, and have a pair that is outside of the threshold by itself. Where the pairs'
                   % len(apart))
        out.append('are the programs at different positions of their code and of their stack, that is what a')
        out.append('position does: the ratios of the pairs lie on both sides of one, and over the positions they')
        out.append('cancel.')
        out.append('')
        out.append(detail)
        out.append('| --- | ---: | ---: | ---: | ---: | --- | --- |')
        for r in apart:
            out.append(table_row(r, detail=True))
        out.append('')

    if regressions is not None:
        limit = thresholds['baseline']['max_slowdown'] * 100
        out.append('## Against the stored baseline')
        out.append('')
        if not regressions:
            out.append('No benchmark of `%s` is slower in every run than the slowest run of the baseline by more'
                       % a_name)
            out.append('than %g%%.' % limit)
        else:
            out.append('Slower in every run than the slowest run of the baseline by more than %g%%, with' % limit)
            out.append('steady repetitions. This is advisory: a baseline is what one machine did on one day.')
            out.append('')
            out.append('| Benchmark | baseline, slowest run | now, fastest run | slower by |')
            out.append('| --- | ---: | ---: | ---: |')
            for item in regressions:
                out.append('| `%s` | %s | %s | %.1f%% |' % (item['name'], fmt_time(item['baseline_ns']),
                                                           fmt_time(item['now_ns']), item['slowdown'] * 100))
        out.append('')

    out.append('## All benchmarks')
    out.append('')
    modules = []
    for r in rows:
        module = r['name'].split('/')[0]
        if module not in modules:
            modules.append(module)
    for module in modules:
        out.append('### %s' % module)
        out.append('')
        out.append('| Benchmark | %s | %s | delta | ratio | CV | CV | Pairs within | Verdict |' % (a_name, b_name))
        out.append('| --- | ---: | ---: | ---: | ---: | ---: | ---: | --- | --- |')
        for r in rows:
            if r['name'].split('/')[0] == module:
                out.append(table_row(r, detail=False))
        out.append('')
    return '\n'.join(out)


def table_row(r, detail):
    delta = '' if r['delta_ns'] is None else ('%+.3g ns' % r['delta_ns'] if abs(r['delta_ns']) < 1e3
                                              else '%+.4g us' % (r['delta_ns'] / 1e3))
    ratio = '' if r['ratio'] is None else '%.3f' % r['ratio']
    head = '| `%s` | %s | %s | %s | %s |' % (r['name'], fmt_time(r['ib']['time'] if r['ib'] else None),
                                              fmt_time(r['upstream']['time'] if r['upstream'] else None),
                                              delta, ratio)
    if detail:
        ratios = ' '.join(('%.3f' % p['ratio']) + ('' if p['quiet'] else '*')
                          for p in r['pairs'] if p['ratio'] is not None)
        return '%s %s | %s |' % (head, ratios, r['note'] or '')
    return '%s %s | %s | %s | %s |' % (head, fmt_cv(r['ib']), fmt_cv(r['upstream']), r['within'] or '', r['verdict'])


def without_host(context):
    """A context without the name of the machine: a report is something that gets passed on."""
    return {k: v for k, v in context.items() if k not in ('host_name', 'executable')}


def json_report(rows, ib_runs, upstream_runs, thresholds, protocol, empty, regressions):
    counts = {v: sum(1 for r in rows if r['verdict'] == v) for v in VERDICTS}
    return {
        'ib_context': without_host(ib_runs[0]['context']),
        'upstream_context': without_host(upstream_runs[0]['context']),
        'protocol': [list(item) for item in protocol],
        'thresholds': thresholds,
        'summary': counts,
        'ratios': summary_of(rows),
        'empty_benchmark': empty,
        'baseline_regressions': regressions,
        'benchmarks': [
            {
                'name': r['name'],
                'verdict': r['verdict'],
                'note': r['note'],
                'rule': r['rule'],
                'delta_ns': r['delta_ns'],
                'ratio': r['ratio'],
                'pairs_within': r['within'],
                'ib': r['ib'],
                'upstream': r['upstream'],
                'pairs': r['pairs'],
            } for r in rows
        ],
    }


def baseline_of(rows, ib_runs, thresholds, protocol):
    """What is stored of the runs of `ib-bench` to hold later runs against."""
    return {
        'about': 'Runs of ib-bench on one machine, to hold later runs on the same machine against. It says '
                 'nothing about another machine, and nothing fails because of it: see docs/BENCHMARKING.md.',
        'context': without_host(ib_runs[0]['context']),
        'protocol': [list(item) for item in protocol],
        'benchmarks': {
            name: {'time_ns': level['time'], 'lo_ns': level['lo'], 'hi_ns': level['hi'], 'cv': level['cv'],
                   'runs': level['runs'], 'repetitions': level['repetitions']}
            for name, level in levels_of_ib(rows, thresholds).items()
        },
    }


# MARK: running the programs

def to_regex(flt):
    """The regular expression that selects for upstream what `flt` selects for `ib-bench`."""
    if flt in ('', 'all'):
        return '.'
    negative = flt.startswith('-')
    body = flt[1:] if negative else flt
    if '*' in body or '?' in body:
        rx = '^' + ''.join('.*' if c == '*' else '.' if c == '?' else re.escape(c) for c in body) + '$'
    else:
        rx = re.escape(body)
    return ('-' + rx) if negative else rx


def one_name(name, as_regex):
    """The filter that selects the benchmark called `name` and no other."""
    if as_regex:
        return '^' + re.escape(name) + '$'
    # A filter of ib-bench without a wildcard selects every name it is a part of, and one with a wildcard has to
    # match the whole name. So the first character becomes a wildcard.
    return '?' + name[1:]


def pin(cpus):
    """Pins this process to `cpus`. The programs it starts inherit that."""
    if not cpus:
        return
    if sys.platform == 'win32':
        import ctypes
        mask = 0
        for cpu in cpus:
            mask |= 1 << cpu
        kernel32 = ctypes.WinDLL('kernel32', use_last_error=True)
        kernel32.GetCurrentProcess.restype = ctypes.c_void_p
        kernel32.SetProcessAffinityMask.argtypes = [ctypes.c_void_p, ctypes.c_size_t]
        if not kernel32.SetProcessAffinityMask(kernel32.GetCurrentProcess(), mask):
            raise OSError('cannot pin to CPUs %s: error %d' % (cpus, ctypes.get_last_error()))
    elif hasattr(os, 'sched_setaffinity'):
        os.sched_setaffinity(0, set(cpus))
    else:
        print('compare.py: this system has no way to pin a process, running unpinned', file=sys.stderr)


def start(cmd, args):
    flags = 0
    if sys.platform == 'win32' and args.high_priority:
        flags = 0x00000080  # HIGH_PRIORITY_CLASS
    proc = subprocess.run(cmd, stdout=subprocess.PIPE, stderr=subprocess.PIPE, creationflags=flags)
    if proc.returncode != 0:
        raise RuntimeError('%s exited with %d: %s' % (cmd[0], proc.returncode, proc.stderr.decode(errors='replace')))
    return proc.stdout.decode('utf-8', errors='replace')


def list_names(exe, flt, args):
    return [line.strip() for line in start([exe, '--benchmark_list_tests', '--benchmark_filter=%s' % flt],
                                           args).splitlines() if line.strip()]


def stack_offset_of(args, round_no):
    """Where round `round_no` has the stack of the benchmark functions, or None to leave it where it is."""
    if not args.stack_offsets:
        return None
    return args.stack_offsets[round_no % len(args.stack_offsets)]


def run_one(exe, flt, name, args, out_path, stack_offset=None):
    """Runs one benchmark of one program. Returns the context of the run and the entries of that benchmark."""
    cmd = [exe, '--benchmark_filter=%s' % flt, '--benchmark_repetitions=%d' % args.repetitions,
           '--benchmark_min_time=%gs' % args.min_time, '--benchmark_out=%s' % out_path,
           '--benchmark_out_format=json']
    if args.warmup > 0:
        cmd.append('--benchmark_min_warmup_time=%g' % args.warmup)
    if stack_offset is not None:
        cmd.append('--benchmark_stack_offset=%d' % stack_offset)
    start(cmd, args)
    with open(out_path, encoding='utf-8') as f:
        doc = json.load(f)
    os.remove(out_path)
    return doc.get('context', {}), [e for e in doc.get('benchmarks', []) if e.get('run_name', e['name']) == name]


def rounds_of(args):
    if args.rounds is not None:
        return args.rounds
    return max(3, len(args.ib_exe), len(args.upstream_exe), len(args.stack_offsets))


def failures_of(ib_paths, upstream_paths, args):
    """The benchmarks that fail over the pairs there are so far: the ones that `--confirm` runs again."""
    thresholds, _ = load_thresholds(args.thresholds)
    rows = compare([load_results(p, args.metric) for p in ib_paths],
                   [load_results(p, args.metric) for p in upstream_paths], thresholds)
    return [r['name'] for r in rows if r['verdict'] == FAIL]


def run_both(args):
    """Runs the two programs, benchmark by benchmark, and writes the results of every round into two files.

    A round goes through all benchmarks once. For every benchmark, one program runs it and then the other, so
    the two times of a pair are seconds apart, and not the minutes that a run of all benchmarks takes: what the
    machine does in between is next to nothing. Which program goes first alternates from round to round. A
    round uses the next of the programs that were given for each side, and the next of the stack offsets.

    With `--confirm`, the benchmarks that fail over these rounds get that many rounds more, to themselves. A
    few pairs can agree by chance: a program is not at the same place in memory in every run, and a pair in
    which a run scatters does not count, so that a verdict can rest on one pair. A difference between the
    harnesses is in the new pairs as well.
    """
    work = args.work_dir or tempfile.mkdtemp(prefix='ib-bench-compare-')
    os.makedirs(work, exist_ok=True)
    pin(args.cpus)

    # Absolute paths: a program is not found by a relative one on every system. The second program takes a
    # regular expression, unless it is another build of ib-bench.
    exes = {'ib': [os.path.abspath(p) for p in args.ib_exe],
            'upstream': [os.path.abspath(p) for p in args.upstream_exe]}
    as_regex = {'ib': False, 'upstream': not args.control}
    names = list_names(exes['ib'][0], args.filter, args)
    there = set(list_names(exes['upstream'][0], to_regex(args.filter) if as_regex['upstream'] else args.filter, args))
    rounds = rounds_of(args)
    tmp = os.path.join(work, 'one.json')
    paths = {'ib': [], 'upstream': []}

    def run_round(round_no, of, chosen):
        order = ('ib', 'upstream') if round_no % 2 == 0 else ('upstream', 'ib')
        docs = {side: {'context': None, 'benchmarks': []} for side in order}
        for i, name in enumerate(chosen):
            if i % 20 == 0:
                print('compare.py: round %d of %d, benchmark %d of %d' % (round_no + 1, of, i + 1, len(chosen)),
                      file=sys.stderr, flush=True)
            for side in order:
                if side == 'upstream' and name not in there:
                    continue
                exe = exes[side][round_no % len(exes[side])]
                context, entries = run_one(exe, one_name(name, as_regex[side]), name, args, tmp,
                                           stack_offset_of(args, round_no))
                if docs[side]['context'] is None:
                    docs[side]['context'] = context
                docs[side]['benchmarks'] += entries
        for side in ('ib', 'upstream'):
            out_path = os.path.join(work, '%s-%d.json' % (side, round_no + 1))
            with open(out_path, 'w', encoding='utf-8', newline='\n') as f:
                json.dump({'context': docs[side]['context'] or {}, 'benchmarks': docs[side]['benchmarks']}, f, indent=1)
                f.write('\n')
            paths[side].append(out_path)

    for round_no in range(rounds):
        run_round(round_no, rounds, names)
    if args.confirm > 0:
        failed = failures_of(paths['ib'], paths['upstream'], args)
        if failed:
            print('compare.py: %d of %d fail over %d pairs, and get %d more' % (len(failed), len(names), rounds,
                                                                              args.confirm), file=sys.stderr, flush=True)
            for round_no in range(rounds, rounds + args.confirm):
                run_round(round_no, rounds + args.confirm, failed)
    return paths['ib'], paths['upstream'], work


# MARK: the command line

def parse_cpus(text):
    return [int(x) for x in text.split(',') if x != '']


def programs_line(paths):
    return ', '.join('`%s`' % os.path.splitext(os.path.basename(p))[0] for p in paths)


def pairs_line(counts, files):
    """How many pairs the benchmarks of given files have, for the head of a report."""
    counts = [n for n in counts if n > 0]
    if not counts or min(counts) == max(counts):
        return '%d' % (counts[0] if counts else files)
    return '%d to %d: a benchmark has the pairs that it was run in' % (min(counts), max(counts))


def main(argv):
    ap = argparse.ArgumentParser(description=__doc__.split('\n')[0])
    ap.add_argument('--ib', nargs='+', default=[], metavar='JSON', help='results of ib-bench, one file per run')
    ap.add_argument('--upstream', nargs='+', default=[], metavar='JSON',
                    help='results of ib-bench-upstream, one file per run: the k-th is the pair of the k-th of --ib')
    ap.add_argument('--run', action='store_true', help='run the two programs instead of reading results')
    ap.add_argument('--ib-exe', nargs='+', default=[], metavar='EXE',
                    help='ib-bench, with --run. Several builds of it, which differ in where their code is, are '
                         'used one after the other, a round each')
    ap.add_argument('--upstream-exe', nargs='+', default=[], metavar='EXE',
                    help='ib-bench-upstream, with --run, and as many builds of it')
    ap.add_argument('--control', action='store_true',
                    help='the second program is another build of ib-bench, not upstream: a comparison of the '
                         'harness with itself, which shows what a difference between two programs is worth')
    ap.add_argument('--labels', nargs=2, metavar=('FIRST', 'SECOND'), help='what the report calls the two programs')
    ap.add_argument('--filter', default='', help='which benchmarks to run, in the syntax of ib-bench. A filter '
                                                 'that starts with a dash is written --filter=-...')
    ap.add_argument('--repetitions', type=int, default=10)
    ap.add_argument('--min-time', type=float, default=1.0, help='seconds per repetition')
    ap.add_argument('--warmup', type=float, default=0.1, help='seconds of warm-up per benchmark, 0 for none')
    ap.add_argument('--rounds', type=int, help='how often each benchmark is run by each program. Default: once '
                                               'per build and per stack offset that was given, and three times '
                                               'at least')
    ap.add_argument('--stack-offsets', type=parse_cpus, default=[], metavar='N[,N...]',
                    help='with --run: how far down the stack the benchmark functions are called, in bytes. A '
                         'round uses the next of them, for both programs: their --benchmark_stack_offset')
    ap.add_argument('--confirm', type=int, default=0, metavar='N',
                    help='with --run: run the benchmarks that fail in N pairs more, and judge them over all of '
                         'their pairs. A difference between the harnesses is in every one of those too')
    ap.add_argument('--cpus', type=parse_cpus, default=[], metavar='N[,N...]',
                    help='pin the programs to these CPUs: one for single-threaded suites, as many as threads otherwise')
    ap.add_argument('--high-priority', action='store_true', help='Windows: run the programs at high priority')
    ap.add_argument('--work-dir', help='where --run keeps the results of the rounds')
    ap.add_argument('--metric', choices=['real_time', 'cpu_time'], default='real_time',
                    help='the time that is compared. The wall clock by default: the CPU clock of a thread ticks '
                         'every 15.6 ms on Windows')
    ap.add_argument('--thresholds', help='default: docs/bench-thresholds.json')
    ap.add_argument('--out', help='the report in Markdown; printed when not given')
    ap.add_argument('--json-out', help='the report in JSON')
    ap.add_argument('--baseline', help='stored runs of ib-bench to hold these against')
    ap.add_argument('--write-baseline', help='store the runs of ib-bench as a baseline')
    ap.add_argument('--note', action='append', default=[], metavar='TEXT',
                    help='a line for the head of the report, for what the results do not say about themselves: '
                         'how they were made')
    ap.add_argument('--strict', action='store_true',
                    help='exit with 1 when a benchmark fails, or is slower than the baseline')
    ap.add_argument('--self-test', action='store_true', help='check the arithmetic of this script and exit')
    args = ap.parse_args(argv)

    if args.self_test:
        return self_test()
    if args.confirm < 0 or (args.confirm > 0 and not args.run):
        ap.error('--confirm takes a number of rounds, and needs --run: it runs the programs again')

    names = tuple(args.labels) if args.labels else (
        'ib-bench', 'ib-bench (another build)' if args.control else 'ib-bench-upstream')
    protocol = [('Compared', 'the %s per iteration' % ('wall clock time' if args.metric == 'real_time'
                                                         else 'CPU time'))]
    if args.run:
        if not args.ib_exe or not args.upstream_exe:
            ap.error('--run needs --ib-exe and --upstream-exe')
        ib_paths, upstream_paths, work = run_both(args)
        protocol += [
            ('Pairs', '%d. The two programs take turns benchmark by benchmark, and which of them goes first '
                      'alternates from pair to pair' % rounds_of(args)),
            ('Programs', '%s against %s%s' % (
                programs_line(args.ib_exe), programs_line(args.upstream_exe),
                ', the next of each in every pair' if max(len(args.ib_exe), len(args.upstream_exe)) > 1 else '')),
            ('Stack', ('moved down by %s bytes, the next in every pair'
                       % ', '.join(str(n) for n in args.stack_offsets)) if args.stack_offsets else 'where it is'),
            ('Failures', ('a benchmark that fails over these pairs is run in %d more, and judged over all of its '
                          'pairs' % args.confirm) if args.confirm > 0 else 'judged over these pairs'),
            ('Repetitions', '%d per run, of at least %g s each, after %g s of warm-up'
             % (args.repetitions, args.min_time, args.warmup)),
            ('Pinned to', ('CPU ' + ', '.join(str(c) for c in args.cpus)) if args.cpus else 'nothing'),
            ('Filter', '`%s`' % (args.filter or 'all')),
        ]
    else:
        if not args.ib or not args.upstream:
            ap.error('give --ib and --upstream, or --run')
        if len(args.ib) != len(args.upstream):
            ap.error('--ib and --upstream take the same number of files: the k-th of each are a pair')
        ib_paths, upstream_paths = args.ib, args.upstream
    protocol += [('Note', note) for note in args.note]

    thresholds, thresholds_path = load_thresholds(args.thresholds)
    ib_runs = [load_results(p, args.metric) for p in ib_paths]
    upstream_runs = [load_results(p, args.metric) for p in upstream_paths]
    rows = compare(ib_runs, upstream_runs, thresholds)
    empty = check_empty(rows, thresholds)
    if not args.run:
        # files need not have the same benchmarks: the later rounds of --confirm have the ones that failed
        protocol.insert(1, ('Pairs', pairs_line([len(r['pairs']) for r in rows], len(ib_paths))))

    regressions = None
    if args.baseline:
        with open(args.baseline, encoding='utf-8') as f:
            regressions = check_baseline(rows, json.load(f), thresholds)

    text = markdown(rows, ib_runs, upstream_runs, thresholds, thresholds_path, protocol, empty, regressions, names)
    if args.out:
        with open(args.out, 'w', encoding='utf-8', newline='\n') as f:
            f.write(text + '\n')
    else:
        print(text)
    if args.json_out:
        with open(args.json_out, 'w', encoding='utf-8', newline='\n') as f:
            json.dump(json_report(rows, ib_runs, upstream_runs, thresholds, protocol, empty, regressions), f,
                      indent=1)
            f.write('\n')
    if args.write_baseline:
        os.makedirs(os.path.dirname(os.path.abspath(args.write_baseline)), exist_ok=True)
        with open(args.write_baseline, 'w', encoding='utf-8', newline='\n') as f:
            json.dump(baseline_of(rows, ib_runs, thresholds, protocol), f, indent=1, sort_keys=True)
            f.write('\n')

    counts = {v: sum(1 for r in rows if r['verdict'] == v) for v in VERDICTS}
    print('compare.py: %d benchmarks: %s' % (len(rows), ', '.join('%d %s' % (counts[v], v) for v in VERDICTS
                                                                   if counts[v])), file=sys.stderr)
    failed = counts[FAIL] > 0 or counts[ERROR] > 0 or (empty is not None and not empty['ok']) or bool(regressions)
    return 1 if (args.strict and failed) else 0


# MARK: self-test

def self_test():
    def close(a, b, eps=1e-12):
        return abs(a - b) <= eps * max(1.0, abs(a), abs(b))

    s = stats_of([1.0, 2.0, 3.0, 4.0])
    assert s['median'] == 2.5 and s['mean'] == 2.5 and s['n'] == 4, s
    assert close(s['stddev'], math.sqrt(5.0 / 3.0)), s
    assert close(s['cv'], math.sqrt(5.0 / 3.0) / 2.5), s
    s = stats_of([3.0, 1.0, 2.0])
    assert s['median'] == 2.0 and s['min'] == 1.0 and s['max'] == 3.0, s
    s = stats_of([7.0])
    assert s['median'] == 7.0 and s['cv'] is None and s['stddev'] is None, s

    noisy, steady, single = stats_of([1.0, 2.0]), stats_of([1.0, 1.01]), stats_of([4.0])
    assert not is_quiet(noisy, 0.05) and is_quiet(steady, 0.05) and is_quiet(single, 0.05)
    assert level_of([noisy], 0.05) is None
    level = level_of([noisy, steady, single], 0.05)
    assert close(level['time'], math.sqrt(1.005 * 4.0)) and level['lo'] == 1.005 and level['hi'] == 4.0, level
    assert level['runs'] == 2 and level['repetitions'] == 3 and close(level['cv'], steady['cv']), level
    assert middle([3.0, 1.0, 2.0]) == 2.0 and middle([4.0, 1.0, 2.0, 3.0]) == 2.5 and middle([5.0]) == 5.0
    assert close(geomean([2.0, 8.0]), 4.0) and close(geomean([3.0]), 3.0) and close(geomean([1.0, 10.0, 100.0]), 10.0)
    assert thread_count('sync/mutex/lock/threads:4') == 4 and thread_count('alloc/vec/push/16') == 1
    assert thread_count('a/threads:16/real_time') == 16

    t = dict(BUILTIN_THRESHOLDS)
    # below 50 ns: two nanoseconds, and not more than half as much again
    assert judge_times(t, 12.0, 10.5)[0] and not judge_times(t, 13.0, 10.5)[0]
    assert not judge_times(t, 1.0, 0.5)[0]  # within two nanoseconds, and twice as slow
    assert judge_times(t, 0.5, 1.0)[0]  # faster is fine
    # 50 ns to 1 us: ten percent either way
    assert judge_times(t, 109.0, 100.0)[0] and not judge_times(t, 111.0, 100.0)[0]
    assert judge_times(t, 91.0, 100.0)[0] and not judge_times(t, 89.0, 100.0)[0]
    # from 1 us: five percent
    assert judge_times(t, 2090.0, 2000.0)[0] and not judge_times(t, 2110.0, 2000.0)[0]
    assert band_for(t, 49.9) is t['bands'][0] and band_for(t, 50.0) is t['bands'][1]
    assert band_for(t, 999.9) is t['bands'][1] and band_for(t, 1000.0) is t['bands'][2]

    assert to_regex('') == '.' and to_regex('all') == '.'
    assert to_regex('vec') == 'vec'
    assert re.search(to_regex('alloc/*'), 'alloc/vec/push/16') and not re.search(to_regex('alloc/*'), 'x/alloc/y')
    assert re.search(to_regex('a?c'), 'abc') and not re.search(to_regex('a?c'), 'abbc')
    assert to_regex('-vec') == '-vec'
    assert re.search(to_regex('a.b'), 'a.b') and not re.search(to_regex('a.b'), 'axb')
    assert one_name('bench/keep_running', False) == '?ench/keep_running'
    assert re.search(one_name('a/b.c/threads:4', True), 'a/b.c/threads:4')
    assert not re.search(one_name('a/b.c/threads:4', True), 'a/bxc/threads:4')
    assert not re.search(one_name('bench/keep_running', True), 'bench/keep_running_batch')

    # the rounds go through the builds and the stack offsets, and there are three at least
    given = argparse.Namespace(rounds=None, ib_exe=['a'], upstream_exe=['b'], stack_offsets=[])
    assert rounds_of(given) == 3 and stack_offset_of(given, 0) is None
    given = argparse.Namespace(rounds=None, ib_exe=['a'] * 4, upstream_exe=['b'] * 4, stack_offsets=[0, 16, 32, 48])
    assert rounds_of(given) == 4
    assert [stack_offset_of(given, k) for k in range(5)] == [0, 16, 32, 48, 0]
    given = argparse.Namespace(rounds=2, ib_exe=['a'], upstream_exe=['b'], stack_offsets=[0, 16, 32, 48, 64])
    assert rounds_of(given) == 2

    def run(entries):
        return {'path': '', 'context': {}, 'order': list(dict.fromkeys(e[0] for e in entries)),
                'times': {n: ts for n, ts, err in entries if err is None},
                'errors': {n: err for n, ts, err in entries if err is not None}}

    def around(x):
        return [x, x * 1.001, x * 0.999]

    def one(ib_times, upstream_times, name='x'):
        """The row of a benchmark with these medians in the runs of the two programs."""
        rows = compare([run([(name, around(v), None)]) for v in ib_times],
                       [run([(name, around(v), None)]) for v in upstream_times], t)
        return rows[0]

    t['divergences'] = [{'pattern': 'known/*', 'reason': 'recorded'}]
    ib = [run([('same', [100.0, 100.5, 99.5], None), ('slow', [2000.0, 2001.0, 1999.0], None),
               ('known/x', [300.0, 300.5, 299.5], None), ('noisy', [100.0, 150.0, 60.0], None),
               ('broken', None, 'boom'), ('only_ib', [1.0, 1.0], None)])]
    up = [run([('same', [101.0, 100.0, 100.5], None), ('slow', [1000.0, 1001.0, 999.0], None),
               ('known/x', [100.0, 100.5, 99.5], None), ('noisy', [100.0, 100.1, 99.9], None),
               ('broken', [5.0, 5.0], None), ('only_up', [1.0, 1.0], None)])]
    verdicts = {r['name']: r['verdict'] for r in compare(ib, up, t)}
    assert verdicts == {'same': PASS, 'slow': FAIL, 'known/x': DIVERGENCE, 'noisy': UNSTABLE, 'broken': ERROR,
                        'only_ib': MISSING, 'only_up': MISSING}, verdicts

    # The machine got faster between the pairs, by more than any threshold. Within a pair nothing changed.
    row = one([160.0, 100.0, 101.0], [160.0, 100.0, 100.0])
    assert row['verdict'] == PASS and row['within'] == '3 of 3' and close(row['ratio'], 1.01 ** (1.0 / 3.0)), row
    assert close(row['ib']['time'], (160.0 * 100.0 * 101.0) ** (1.0 / 3.0)), row
    # Four positions of the code: each program takes the same four times, in another order. No pair is within
    # the threshold, and over the four there is no difference at all.
    row = one([22.0, 28.0, 21.0, 15.0], [15.0, 22.0, 28.0, 21.0])
    assert row['verdict'] == PASS and row['within'] == '0 of 4' and close(row['ratio'], 1.0), row
    assert is_apart(row) and not is_apart(one([100.0, 100.0], [100.0, 100.0]))
    # every pair outside, on the same side: a finding
    row = one([130.0, 131.0, 129.0], [100.0, 100.0, 100.0])
    assert row['verdict'] == FAIL and row['within'] == '0 of 3' and close(row['ratio'], 1.3, 1e-4), row
    row = one([70.0, 71.0, 69.0], [100.0, 100.0, 100.0], name='known/y')
    assert row['verdict'] == DIVERGENCE and row['note'] == 'recorded', row
    # outside over all pairs, and one pair within: no finding
    row = one([130.0, 131.0, 100.0], [100.0, 100.0, 100.0])
    assert row['verdict'] == UNSTABLE and row['within'] == '1 of 3' and 'within it in 1 of 3' in row['note'], row
    # outside over all pairs, and the pairs on both sides
    row = one([150.0, 150.0, 80.0], [100.0, 100.0, 100.0])
    assert row['verdict'] == UNSTABLE and 'slower one in 2 and the faster one in 1' in row['note'], row
    # the pairs on both sides, and within over all of them
    row = one([130.0, 70.0, 100.0], [100.0, 100.0, 100.0])
    assert row['verdict'] == PASS and row['within'] == '1 of 3' and is_apart(row), row

    # More pairs, which is what --confirm gets for a failure. A difference that is in every one of them stays a
    # finding, and one that the first four agreed on by chance is none.
    row = one([2600.0] * 4 + [2610.0] * 8, [2000.0] * 12)
    assert row['verdict'] == FAIL and row['within'] == '0 of 12', row
    row = one([2600.0] * 4 + [2000.0] * 8, [2000.0] * 12)
    assert row['verdict'] == UNSTABLE and 'within it in 8 of 12' in row['note'], row
    row = one([2600.0] * 2 + [2000.0] * 10, [2000.0] * 12)
    assert row['verdict'] == PASS and row['within'] == '10 of 12', row
    # The rounds of --confirm have the benchmarks that failed and no others: a benchmark has the pairs that it
    # was run in.
    first = [run([('a', around(2600.0), None), ('b', around(2000.0), None)])]
    again = [run([('a', around(2000.0), None)])]
    level = [run([('a', around(2000.0), None), ('b', around(2000.0), None)])]
    by_name = {r['name']: r for r in compare(first + again, level + again, t)}
    assert len(by_name['a']['pairs']) == 2 and len(by_name['b']['pairs']) == 1, by_name
    assert by_name['a']['verdict'] == UNSTABLE and by_name['b']['verdict'] == PASS, by_name
    assert pairs_line([4, 4, 4], 4) == '4' and pairs_line([], 3) == '3'
    assert pairs_line([4, 12, 4], 12) == '4 to 12: a benchmark has the pairs that it was run in'

    # a pair in which one run scatters does not count, and on several threads it is the end of it
    noisy_first = [run([('c/threads:4', [100.0, 150.0, 60.0], None), ('c', [100.0, 150.0, 60.0], None)]),
                   run([('c/threads:4', [100.0, 100.1, 99.9], None), ('c', [100.0, 100.1, 99.9], None)])]
    steady_both = [run([('c/threads:4', [100.0, 100.1, 99.9], None), ('c', [100.0, 100.1, 99.9], None)]),
                   run([('c/threads:4', [100.0, 100.1, 99.9], None), ('c', [100.0, 100.1, 99.9], None)])]
    by_name = {r['name']: r for r in compare(noisy_first, steady_both, t)}
    assert by_name['c/threads:4']['verdict'] == UNSTABLE and by_name['c']['verdict'] == PASS, by_name
    assert by_name['c']['within'] == '1 of 1', by_name['c']

    rows = compare([run([('bench/empty', [3.0, 3.0], None)])], [run([('bench/empty', [0.5, 0.5], None)])], t)
    assert check_empty(rows, t)['ok'] is False
    rows = compare([run([('bench/empty', [1.0, 1.0], None)])], [run([('bench/empty', [0.5, 0.5], None)])], t)
    assert check_empty(rows, t)['ok'] is True

    # Against a baseline, a benchmark is slower when its fastest run is slower than the slowest of the baseline.
    rows = compare([run([('a', around(120.0), None), ('b', around(101.0), None), ('c', around(120.0), None)]),
                    run([('a', around(125.0), None), ('b', around(102.0), None), ('c', around(150.0), None)])],
                   [run([('a', around(120.0), None), ('b', around(101.0), None), ('c', around(120.0), None)]),
                    run([('a', around(125.0), None), ('b', around(102.0), None), ('c', around(150.0), None)])], t)
    base = {'benchmarks': {'a': {'time_ns': 100.0, 'hi_ns': 101.0}, 'b': {'time_ns': 100.0, 'hi_ns': 100.0},
                           'c': {'time_ns': 100.0, 'hi_ns': 130.0}}}
    flagged = check_baseline(rows, base, t)
    assert [x['name'] for x in flagged] == ['a'] and close(flagged[0]['slowdown'], 120.0 / 101.0 - 1.0), flagged
    stored = baseline_of(rows, [run([])], t, [('Pairs', '2')])
    assert close(stored['benchmarks']['a']['time_ns'], math.sqrt(120.0 * 125.0)), stored
    assert stored['benchmarks']['c']['lo_ns'] == 120.0 and stored['benchmarks']['c']['hi_ns'] == 150.0, stored
    assert stored['benchmarks']['b']['runs'] == 2, stored

    stats = summary_of(compare(ib, up, t))
    assert stats['benchmarks'] == 3 and stats['ib_slower'] == 2 and stats['ib_faster'] == 1, stats
    text = markdown(compare(ib, up, t), ib, up, t, None, [('Compared', 'x')], None, None, ('a', 'b'))
    assert '| FAIL | 1 |' in text and '`known/x`' in text and 'recorded' in text, text
    print('compare.py: self-test passed')
    return 0


if __name__ == '__main__':
    sys.exit(main(sys.argv[1:]))
