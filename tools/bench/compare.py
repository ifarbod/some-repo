#!/usr/bin/env python3
# SPDX-FileCopyrightText: 2026 iFarbod
#
# SPDX-License-Identifier: LicenseRef-Proprietary
"""Holds the results of `ib-bench` against the ones of `ib-bench-upstream`.

The two programs are the same benchmark suites under two harnesses: `ib::bench`, and upstream Google Benchmark
(see tools/bench/compare/README.md). This script compares what they report for every benchmark, judges the
difference by the thresholds of docs/bench-thresholds.json, and writes a report in Markdown and in JSON.

It works on results that are there already, the k-th file of one program with the k-th of the other:

    compare.py --ib ib-1.json ib-2.json --upstream upstream-1.json upstream-2.json --out report.md

or runs the two programs itself, pinned to a CPU and in an order that cancels drift:

    compare.py --run --ib-exe build/.../ib-bench --upstream-exe build/compare/ib-bench-upstream \\
        --filter 'bench/*' --out report.md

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

    Run k of one program and run k of the other were made one after the other, so whatever the machine was
    doing at the time, it was doing it to both. A pair is judged for itself: the two medians, by the thresholds.
    That is what makes a difference between the programs out of two runs. Holding a run of one against a run of
    the other from another time of the day compares the times of the day.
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
    quiet = [p for p in both if p['quiet']]
    if not quiet:
        return UNSTABLE, 'in no pair of runs do the repetitions of both programs hold still to %g%%' % (max_cv * 100)

    # What the report shows is the pair in the middle: the times of the two programs at one moment. With an even
    # number of pairs it is the two in the middle, averaged.
    ordered = sorted(quiet, key=lambda p: p['ratio'])
    mid = len(ordered) // 2
    shown = [ordered[mid]] if len(ordered) % 2 == 1 else [ordered[mid - 1], ordered[mid]]
    for side in ('ib', 'upstream'):
        cvs = [p[side]['cv'] for p in quiet if p[side]['cv'] is not None]
        row[side] = {'time': sum(p[side]['median'] for p in shown) / len(shown), 'cv': max(cvs) if cvs else None}
    row['ratio'] = middle([p['ratio'] for p in quiet])
    row['delta_ns'] = row['ib']['time'] - row['upstream']['time']
    row['rule'] = judge_times(thresholds, row['ib']['time'], row['upstream']['time'])[1]
    within = sum(1 for p in quiet if p['within'])
    row['within'] = '%d of %d' % (within, len(quiet))

    # Threads that contend for one object settle into one of several states, and which one is not up to the
    # harness. A run of such a benchmark that holds still has caught one of the states.
    threads = thread_count(row['name'])
    if threads > 1 and len(quiet) < len(both):
        return UNSTABLE, 'on %d threads, and in %d of %d pairs the repetitions scatter by more than %g%%' % (
            threads, len(both) - len(quiet), len(both), max_cv * 100)

    outside = [p for p in quiet if not p['within']]
    if within * 2 > len(quiet):
        return PASS, None
    if len(outside) * 2 > len(quiet):
        slower = sum(1 for p in outside if p['delta_ns'] > 0)
        if slower not in (0, len(outside)):
            return UNSTABLE, 'the pairs disagree: ib is the slower one in %d and the faster one in %d' % (
                slower, len(outside) - slower)
        reason = divergence_for(thresholds, row['name'])
        if reason is not None:
            return DIVERGENCE, reason
        return FAIL, None
    return UNSTABLE, 'the pairs disagree: %s are within the threshold' % row['within']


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

    A run whose repetitions scatter is left out, and the medians of the others are averaged. Two starts of a
    program do not land on the same time, and none of them is the true one.
    """
    quiet = [x for x in sets if is_quiet(x, max_cv)]
    if not quiet:
        return None
    medians = [x['median'] for x in quiet]
    cvs = [x['cv'] for x in quiet if x['cv'] is not None]
    return {'time': sum(medians) / len(medians), 'lo': min(medians), 'hi': max(medians),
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
    """The benchmarks of `ib-bench` that got slower than a stored run of the same machine. Advisory."""
    spec = thresholds['baseline']
    flagged = []
    for name, now in levels_of_ib(rows, thresholds).items():
        then = baseline.get('benchmarks', {}).get(name)
        if then is None or then['time_ns'] <= 0:
            continue
        slowdown = now['time'] / then['time_ns'] - 1.0
        steady = now['cv'] is not None and now['cv'] <= spec['max_cv']
        if slowdown > spec['max_slowdown'] and steady:
            flagged.append({'name': name, 'baseline_ns': then['time_ns'], 'now_ns': now['time'],
                            'slowdown': slowdown})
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
        'geometric_mean_ratio': math.exp(sum(math.log(x) for x in ratios) / n),
        'quartiles': [ratios[n // 4], ratios[(3 * n) // 4]],
        'within_2_percent': sum(1 for x in ratios if 0.98 <= x <= 1.02),
        'within_5_percent': sum(1 for x in ratios if 0.95 <= x <= 1.05),
        'ib_slower': sum(1 for x in ratios if x > 1.0),
        'ib_faster': sum(1 for x in ratios if x < 1.0),
    }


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
    out.append('The programs were run in pairs, one right after the other, and every pair is judged for itself:')
    out.append('the median of the repetitions of one program against the median of the other. A benchmark passes')
    out.append('when more than half of its pairs are within the threshold. The times of a row are those of its')
    out.append('middle pair, the ratio is the median of the ratios of its pairs, and CV is the widest scatter of')
    out.append('the repetitions in a run that counted.')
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
    out.append('- PASS: more than half of the pairs are within the threshold for a workload of that length.')
    out.append('- FAIL: more than half are outside, all on the same side, and nothing explains it.')
    out.append('- DIVERGENCE: the same, for a reason that docs/BENCHMARKING.md records.')
    out.append('- UNSTABLE: there is nothing to compare. No pair has repetitions that hold still to %g%% in both'
               % (thresholds['max_cv'] * 100))
    out.append('  programs, or the pairs disagree with each other. The note of each says which.')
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
        out.append('| Benchmark | %s | %s | delta | ratio | ratios of the pairs | Note |' % (a_name, b_name))
        out.append('| --- | ---: | ---: | ---: | ---: | --- | --- |')
        for r in chosen:
            out.append(table_row(r, detail=True))
        out.append('')

    if regressions is not None:
        out.append('## Against the stored baseline')
        out.append('')
        if not regressions:
            out.append('No benchmark of `%s` is slower than the baseline by more than %g%%.'
                       % (a_name, thresholds['baseline']['max_slowdown'] * 100))
        else:
            out.append('Slower than the baseline by more than %g%%, with steady repetitions. This is advisory: a'
                       % (thresholds['baseline']['max_slowdown'] * 100))
            out.append('baseline is the run of one machine on one day.')
            out.append('')
            out.append('| Benchmark | baseline | now | slower by |')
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


def run_once(exe, flt, args, out_path):
    cmd = [exe, '--benchmark_filter=%s' % flt, '--benchmark_repetitions=%d' % args.repetitions,
           '--benchmark_min_time=%gs' % args.min_time, '--benchmark_out=%s' % out_path,
           '--benchmark_out_format=json']
    if args.warmup > 0:
        cmd.append('--benchmark_min_warmup_time=%g' % args.warmup)
    flags = 0
    if sys.platform == 'win32' and args.high_priority:
        flags = 0x00000080  # HIGH_PRIORITY_CLASS
    proc = subprocess.run(cmd, stdout=subprocess.DEVNULL, stderr=subprocess.PIPE, creationflags=flags)
    if proc.returncode != 0:
        raise RuntimeError('%s exited with %d: %s' % (exe, proc.returncode, proc.stderr.decode(errors='replace')))


def run_both(args):
    """Runs the two programs `rounds` times each, alternating which goes first: A B, B A, A B."""
    work = args.work_dir or tempfile.mkdtemp(prefix='ib-bench-compare-')
    os.makedirs(work, exist_ok=True)
    pin(args.cpus)

    # Absolute paths: a program is not found by a relative one on every system. The second program takes a
    # regular expression, unless it is another build of ib-bench.
    sides = {'ib': (os.path.abspath(args.ib_exe), args.filter),
             'upstream': (os.path.abspath(args.upstream_exe), args.filter if args.control else to_regex(args.filter))}
    paths = {'ib': [], 'upstream': []}
    for round_no in range(args.rounds):
        order = ('ib', 'upstream') if round_no % 2 == 0 else ('upstream', 'ib')
        for side in order:
            exe, flt = sides[side]
            out_path = os.path.join(work, '%s-%d.json' % (side, round_no + 1))
            print('compare.py: round %d of %d, %s' % (round_no + 1, args.rounds, side), file=sys.stderr, flush=True)
            run_once(exe, flt, args, out_path)
            paths[side].append(out_path)
    return paths['ib'], paths['upstream'], work


# MARK: the command line

def parse_cpus(text):
    return [int(x) for x in text.split(',') if x != '']


def main(argv):
    ap = argparse.ArgumentParser(description=__doc__.split('\n')[0])
    ap.add_argument('--ib', nargs='+', default=[], metavar='JSON', help='results of ib-bench, one file per run')
    ap.add_argument('--upstream', nargs='+', default=[], metavar='JSON',
                    help='results of ib-bench-upstream, one file per run: the k-th is the pair of the k-th of --ib')
    ap.add_argument('--run', action='store_true', help='run the two programs instead of reading results')
    ap.add_argument('--ib-exe', help='ib-bench, with --run')
    ap.add_argument('--upstream-exe', help='ib-bench-upstream, with --run')
    ap.add_argument('--control', action='store_true',
                    help='the second program is another build of ib-bench, not upstream: a comparison of the '
                         'harness with itself, which shows what a difference between two programs is worth')
    ap.add_argument('--filter', default='', help='which benchmarks to run, in the syntax of ib-bench. A filter '
                                                 'that starts with a dash is written --filter=-...')
    ap.add_argument('--repetitions', type=int, default=10)
    ap.add_argument('--min-time', type=float, default=1.0, help='seconds per repetition')
    ap.add_argument('--warmup', type=float, default=0.1, help='seconds of warm-up per benchmark, 0 for none')
    ap.add_argument('--rounds', type=int, default=3, help='how often each program is run')
    ap.add_argument('--cpus', type=parse_cpus, default=[], metavar='N[,N...]',
                    help='pin the programs to these CPUs: one for single-threaded suites, as many as threads otherwise')
    ap.add_argument('--high-priority', action='store_true', help='Windows: run the programs at high priority')
    ap.add_argument('--work-dir', help='where --run keeps the results of the single runs')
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

    names = ('ib-bench', 'ib-bench (relinked)' if args.control else 'ib-bench-upstream')
    protocol = [('Compared', 'the %s per iteration' % ('wall clock time' if args.metric == 'real_time'
                                                         else 'CPU time'))]
    if args.run:
        if not args.ib_exe or not args.upstream_exe:
            ap.error('--run needs --ib-exe and --upstream-exe')
        ib_paths, upstream_paths, work = run_both(args)
        protocol += [
            ('Pairs', '%d, alternating which program goes first' % args.rounds),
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
        protocol += [('Pairs', '%d' % len(ib_paths))]
    protocol += [('Note', note) for note in args.note]

    thresholds, thresholds_path = load_thresholds(args.thresholds)
    ib_runs = [load_results(p, args.metric) for p in ib_paths]
    upstream_runs = [load_results(p, args.metric) for p in upstream_paths]
    rows = compare(ib_runs, upstream_runs, thresholds)
    empty = check_empty(rows, thresholds)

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
    def close(a, b):
        return abs(a - b) <= 1e-12 * max(1.0, abs(a), abs(b))

    s = stats_of([1.0, 2.0, 3.0, 4.0])
    assert s['median'] == 2.5 and s['mean'] == 2.5 and s['n'] == 4, s
    assert close(s['stddev'], math.sqrt(5.0 / 3.0)), s
    assert close(s['cv'], math.sqrt(5.0 / 3.0) / 2.5), s
    s = stats_of([3.0, 1.0, 2.0])
    assert s['median'] == 2.0 and s['min'] == 1.0 and s['max'] == 3.0, s
    s = stats_of([7.0])
    assert s['median'] == 7.0 and s['cv'] is None and s['stddev'] is None, s

    noisy, steady, single = stats_of([1.0, 2.0]), stats_of([1.0, 1.01]), stats_of([3.0])
    assert not is_quiet(noisy, 0.05) and is_quiet(steady, 0.05) and is_quiet(single, 0.05)
    assert level_of([noisy], 0.05) is None
    level = level_of([noisy, steady, single], 0.05)
    assert close(level['time'], (1.005 + 3.0) / 2) and level['lo'] == 1.005 and level['hi'] == 3.0, level
    assert level['runs'] == 2 and level['repetitions'] == 3 and close(level['cv'], steady['cv']), level
    assert middle([3.0, 1.0, 2.0]) == 2.0 and middle([4.0, 1.0, 2.0, 3.0]) == 2.5 and middle([5.0]) == 5.0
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
    assert row['verdict'] == PASS and row['within'] == '3 of 3' and close(row['ratio'], 1.0), row
    # It got faster in the middle of the first pair. The other two outvote it.
    row = one([160.0, 100.0, 100.0], [100.0, 100.0, 100.0])
    assert row['verdict'] == PASS and row['within'] == '2 of 3' and close(row['ratio'], 1.0), row
    assert row['ib']['time'] == 100.0 and row['upstream']['time'] == 100.0, row
    # two of three outside, on the same side: a finding
    row = one([130.0, 131.0, 100.0], [100.0, 100.0, 100.0])
    assert row['verdict'] == FAIL and row['within'] == '1 of 3' and close(row['ratio'], 1.3), row
    # two of three outside, one on each side: no finding
    row = one([130.0, 70.0, 100.0], [100.0, 100.0, 100.0])
    assert row['verdict'] == UNSTABLE and 'disagree' in row['note'], row
    # one within and one outside
    row = one([130.0, 100.0], [100.0, 100.0])
    assert row['verdict'] == UNSTABLE and row['within'] == '1 of 2', row
    assert close(row['ib']['time'], 115.0) and close(row['ratio'], 1.15), row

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

    rows = compare([run([('a', [120.0, 120.1, 119.9], None), ('b', [101.0, 101.1, 100.9], None)])],
                   [run([('a', [120.0, 120.0], None), ('b', [101.0, 101.0], None)])], t)
    base = {'benchmarks': {'a': {'time_ns': 100.0}, 'b': {'time_ns': 100.0}}}
    assert [x['name'] for x in check_baseline(rows, base, t)] == ['a']
    stored = baseline_of(rows, [run([])], t, [('Pairs', '1')])
    assert close(stored['benchmarks']['a']['time_ns'], 120.0) and stored['benchmarks']['b']['runs'] == 1, stored

    stats = summary_of(compare(ib, up, t))
    assert stats['benchmarks'] == 3 and stats['ib_slower'] == 2 and stats['ib_faster'] == 1, stats
    text = markdown(compare(ib, up, t), ib, up, t, None, [('Compared', 'x')], None, None, ('a', 'b'))
    assert '| FAIL | 1 |' in text and '`known/x`' in text and 'recorded' in text, text
    print('compare.py: self-test passed')
    return 0


if __name__ == '__main__':
    sys.exit(main(sys.argv[1:]))
