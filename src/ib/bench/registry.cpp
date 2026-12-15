// Copyright 2015 Google Inc. All rights reserved.
// SPDX-License-Identifier: Apache-2.0
//
// SPDX-FileCopyrightText: 2026 iFarbod
// Modified: ported from Google Benchmark's src/benchmark_register.cc, src/benchmark_api_internal.cc and
// src/benchmark_name.cc to the ib standard library (no STL). See docs/THIRD_PARTY.md.

#include "ib/bench/registry.hpp"

#include "ib/bench/stats.hpp"
#include "ib/sync/mutex.hpp"

namespace ib::bench
{

// The size of a family is the number of inputs its benchmark is repeated on. The user is told when it is large.
static constexpr usize MAX_FAMILY_SIZE = 100;

static constexpr Str DISABLED_PREFIX = "DISABLED_";

namespace detail
{

auto is_zero(f64 n) -> bool
{
    constexpr auto EPSILON = 2.220446049250313e-16;
    return __builtin_fabs(n) < EPSILON;
}

}  // namespace detail

// MARK: BenchmarkName

auto BenchmarkName::str() const -> String
{
    const Str parts[] = {
        function_name.as_str(),
        args.as_str(),
        min_time.as_str(),
        min_warmup_time.as_str(),
        iterations.as_str(),
        repetitions.as_str(),
        time_type.as_str(),
        threads.as_str(),
    };

    auto res = String{};
    for (const auto part : parts)
    {
        if (part.is_empty())
        {
            continue;
        }
        if (!res.is_empty())
        {
            res.push('/');
        }
        res.push_str(part);
    }
    return res;
}

auto BenchmarkName::clone() const -> BenchmarkName
{
    return BenchmarkName{
        function_name.clone(),
        args.clone(),
        min_time.clone(),
        min_warmup_time.clone(),
        iterations.clone(),
        repetitions.clone(),
        time_type.clone(),
        threads.clone(),
    };
}

// MARK: Benchmark

Benchmark::Benchmark(Str name, Fun fun) : m_name{String::from(name)}, m_fun{fun}
{
    this->compute_statistics("mean", bench::statistics_mean);
    this->compute_statistics("median", bench::statistics_median);
    this->compute_statistics("stddev", bench::statistics_stddev);
    this->compute_statistics("cv", bench::statistics_cv, StatisticUnit::Percentage);

    // not in upstream: the fastest and the slowest repetition
    this->compute_statistics("min", bench::statistics_min);
    this->compute_statistics("max", bench::statistics_max);
}

Benchmark::~Benchmark() = default;

auto Benchmark::name(Str new_name) -> Benchmark&
{
    m_name = String::from(new_name);
    return *this;
}

auto Benchmark::arg(i64 x) -> Benchmark&
{
    ib::assert_(this->args_cnt() == -1 || this->args_cnt() == 1, "Benchmark::arg: `{}` takes {} arguments", m_name,
        this->args_cnt());
    m_args.push(Vec<i64>::from(Slice<const i64>{&x, 1}));
    return *this;
}

auto Benchmark::unit(TimeUnit val) -> Benchmark&
{
    m_time_unit = val;
    m_use_default_time_unit = false;
    return *this;
}

auto Benchmark::unit(Str val) -> Benchmark&
{
    const auto parsed = bench::time_unit_from_str(val);
    ib::assert_(parsed.is_some(), "Benchmark::unit: `{}` is not a time unit, expected ns, us, ms or s", val);
    return this->unit(*parsed);
}

auto Benchmark::range(i64 start, i64 limit) -> Benchmark&
{
    ib::assert_(this->args_cnt() == -1 || this->args_cnt() == 1, "Benchmark::range: `{}` takes {} arguments", m_name,
        this->args_cnt());

    auto arglist = Vec<i64>{};
    detail::add_range(arglist, start, limit, m_range_multiplier);

    for (const auto x : arglist)
    {
        m_args.push(Vec<i64>::from(Slice<const i64>{&x, 1}));
    }
    return *this;
}

auto Benchmark::dense_range(i64 start, i64 limit, i32 step) -> Benchmark&
{
    ib::assert_(this->args_cnt() == -1 || this->args_cnt() == 1, "Benchmark::dense_range: `{}` takes {} arguments",
        m_name, this->args_cnt());
    ib::assert_(start <= limit, "Benchmark::dense_range: limit(={}) is below start(={})", limit, start);
    ib::assert_(step > 0, "Benchmark::dense_range: step(={}) must be positive", step);

    for (auto x = start; x <= limit; x += step)
    {
        m_args.push(Vec<i64>::from(Slice<const i64>{&x, 1}));
    }
    return *this;
}

auto Benchmark::args(Slice<const i64> vals) -> Benchmark&
{
    ib::assert_(this->args_cnt() == -1 || this->args_cnt() == i32(vals.len()),
        "Benchmark::args: `{}` takes {} arguments, got {}", m_name, this->args_cnt(), vals.len());
    m_args.push(Vec<i64>::from(vals));
    return *this;
}

auto Benchmark::arg_pair(i64 x, i64 y) -> Benchmark&
{
    const i64 vals[] = {x, y};
    return this->args(Slice<const i64>{vals});
}

auto Benchmark::ranges(Slice<const Tuple<i64, i64>> specs) -> Benchmark&
{
    ib::assert_(this->args_cnt() == -1 || this->args_cnt() == i32(specs.len()),
        "Benchmark::ranges: `{}` takes {} arguments, got {} ranges", m_name, this->args_cnt(), specs.len());

    auto arglists = Vec<Vec<i64>>{};
    for (const auto& spec : specs)
    {
        auto arglist = Vec<i64>{};
        detail::add_range(arglist, spec.m_0, spec.m_1, m_range_multiplier);
        arglists.push(mem::move(arglist));
    }

    auto views = Vec<Slice<const i64>>{};
    for (const auto& arglist : arglists)
    {
        views.push(arglist.as_slice());
    }
    return this->args_product(views.as_slice());
}

auto Benchmark::args_product(Slice<const Slice<const i64>> arglists) -> Benchmark&
{
    ib::assert_(this->args_cnt() == -1 || this->args_cnt() == i32(arglists.len()),
        "Benchmark::args_product: `{}` takes {} arguments, got {} lists", m_name, this->args_cnt(), arglists.len());

    auto total = usize{1};
    for (const auto arglist : arglists)
    {
        total *= arglist.len();
    }

    // one position per list, advanced like an odometer whose first wheel turns fastest
    auto indices = Vec<usize>{};
    indices.resize(arglists.len(), 0);

    for (auto i = usize{0}; i < total; ++i)
    {
        auto vals = Vec<i64>::with_capacity(arglists.len());
        for (auto k = usize{0}; k < arglists.len(); ++k)
        {
            vals.push(arglists[k][indices[k]]);
        }
        m_args.push(mem::move(vals));

        for (auto k = usize{0}; k < arglists.len(); ++k)
        {
            indices[k] = (indices[k] + 1) % arglists[k].len();
            if (indices[k] != 0)
            {
                break;
            }
        }
    }

    return *this;
}

auto Benchmark::range_pair(i64 lo1, i64 hi1, i64 lo2, i64 hi2) -> Benchmark&
{
    const Tuple<i64, i64> specs[] = {{lo1, hi1}, {lo2, hi2}};
    return this->ranges(Slice<const Tuple<i64, i64>>{specs});
}

auto Benchmark::arg_name(Str val) -> Benchmark&
{
    ib::assert_(this->args_cnt() == -1 || this->args_cnt() == 1, "Benchmark::arg_name: `{}` takes {} arguments", m_name,
        this->args_cnt());
    m_arg_names.clear();
    m_arg_names.push(String::from(val));
    return *this;
}

auto Benchmark::arg_names(Slice<const Str> names) -> Benchmark&
{
    ib::assert_(this->args_cnt() == -1 || this->args_cnt() == i32(names.len()),
        "Benchmark::arg_names: `{}` takes {} arguments, got {} names", m_name, this->args_cnt(), names.len());
    m_arg_names.clear();
    for (const auto val : names)
    {
        m_arg_names.push(String::from(val));
    }
    return *this;
}

auto Benchmark::setup(Callback callback) -> Benchmark&
{
    ib::assert_(callback != nullptr, "Benchmark::setup: the callback is null");
    m_setup = callback;
    return *this;
}

auto Benchmark::teardown(Callback callback) -> Benchmark&
{
    ib::assert_(callback != nullptr, "Benchmark::teardown: the callback is null");
    m_teardown = callback;
    return *this;
}

auto Benchmark::apply(void (*fun)(Benchmark&)) -> Benchmark&
{
    fun(*this);
    return *this;
}

auto Benchmark::range_multiplier(i32 multiplier) -> Benchmark&
{
    ib::assert_(multiplier > 1, "Benchmark::range_multiplier: multiplier(={}) must be greater than 1", multiplier);
    m_range_multiplier = multiplier;
    return *this;
}

auto Benchmark::min_time(f64 seconds) -> Benchmark&
{
    ib::assert_(seconds > 0.0, "Benchmark::min_time: seconds(={}) must be positive", seconds);
    ib::assert_(m_iterations == 0, "Benchmark::min_time: `{}` already has a fixed iteration count", m_name);
    m_min_time = seconds;
    return *this;
}

auto Benchmark::min_warmup_time(f64 seconds) -> Benchmark&
{
    ib::assert_(seconds >= 0.0, "Benchmark::min_warmup_time: seconds(={}) must not be negative", seconds);
    ib::assert_(m_iterations == 0, "Benchmark::min_warmup_time: `{}` already has a fixed iteration count", m_name);
    m_min_warmup_time = seconds;
    return *this;
}

auto Benchmark::iterations(IterationCount n) -> Benchmark&
{
    ib::assert_(n > 0, "Benchmark::iterations: n(={}) must be positive", n);
    ib::assert_(detail::is_zero(m_min_time), "Benchmark::iterations: `{}` already has a minimum time", m_name);
    ib::assert_(detail::is_zero(m_min_warmup_time), "Benchmark::iterations: `{}` already has a warm-up time", m_name);
    m_iterations = n;
    return *this;
}

// the largest count of threads or repetitions the registry stores
static constexpr usize MAX_COUNT = usize(num::I32::MAX);

auto Benchmark::repeats(usize n) -> Benchmark&
{
    ib::assert_(n > 0 && n <= MAX_COUNT, "Benchmark::repeats: n(={}) must be positive", n);
    m_repetitions = i32(n);
    return *this;
}

auto Benchmark::report_aggregates_only(bool value) -> Benchmark&
{
    m_report_mode = value ? ReportMode::AGGREGATES_ONLY : ReportMode::DEFAULT;
    return *this;
}

auto Benchmark::display_aggregates_only(bool value) -> Benchmark&
{
    // once this is called the mode is no longer unspecified, whatever the value
    m_report_mode |= ReportMode::DEFAULT;

    if (value)
    {
        m_report_mode |= ReportMode::DISPLAY_AGGREGATES_ONLY;
    }
    else
    {
        m_report_mode &= ~ReportMode::DISPLAY_AGGREGATES_ONLY;
    }
    return *this;
}

auto Benchmark::measure_process_cpu_time() -> Benchmark&
{
    // can be combined with use_real_time() and use_manual_time()
    m_measure_process_cpu_time = true;
    return *this;
}

auto Benchmark::use_real_time() -> Benchmark&
{
    ib::assert_(!m_use_manual_time, "Benchmark::use_real_time: `{}` already uses manual time", m_name);
    m_use_real_time = true;
    return *this;
}

auto Benchmark::use_manual_time() -> Benchmark&
{
    ib::assert_(!m_use_real_time, "Benchmark::use_manual_time: `{}` already uses real time", m_name);
    m_use_manual_time = true;
    return *this;
}

auto Benchmark::complexity(BigO big_o) -> Benchmark&
{
    m_complexity = big_o;
    return *this;
}

auto Benchmark::complexity(BigOFunc curve) -> Benchmark&
{
    m_complexity_lambda = curve;
    m_complexity = BigO::Lambda;
    return *this;
}

auto Benchmark::compute_statistics(Str stat_name, StatisticsFunc compute, StatisticUnit stat_unit) -> Benchmark&
{
    m_statistics.push(Statistics{String::from(stat_name), compute, stat_unit});
    return *this;
}

auto Benchmark::threads(usize n) -> Benchmark&
{
    ib::assert_(n > 0 && n <= MAX_COUNT, "Benchmark::threads: n(={}) must be positive", n);
    m_thread_counts.push(i32(n));
    return *this;
}

auto Benchmark::thread_range(usize min_threads, usize max_threads, usize mult) -> Benchmark&
{
    ib::assert_(min_threads > 0, "Benchmark::thread_range: min_threads(={}) must be positive", min_threads);
    ib::assert_(max_threads >= min_threads, "Benchmark::thread_range: max_threads(={}) is below min_threads(={})",
        max_threads, min_threads);
    ib::assert_(max_threads <= MAX_COUNT, "Benchmark::thread_range: max_threads(={}) is too large", max_threads);
    ib::assert_(mult >= 2 && mult <= MAX_COUNT, "Benchmark::thread_range: mult(={}) must be at least 2", mult);

    detail::add_range(m_thread_counts, i32(min_threads), i32(max_threads), i32(mult));
    return *this;
}

auto Benchmark::dense_thread_range(usize min_threads, usize max_threads, usize stride) -> Benchmark&
{
    ib::assert_(min_threads > 0, "Benchmark::dense_thread_range: min_threads(={}) must be positive", min_threads);
    ib::assert_(max_threads >= min_threads, "Benchmark::dense_thread_range: max_threads(={}) is below min_threads(={})",
        max_threads, min_threads);
    ib::assert_(max_threads <= MAX_COUNT, "Benchmark::dense_thread_range: max_threads(={}) is too large", max_threads);
    ib::assert_(stride >= 1, "Benchmark::dense_thread_range: stride(={}) must be at least 1", stride);

    for (auto i = min_threads; i < max_threads; i += stride)
    {
        m_thread_counts.push(i32(i));
    }
    m_thread_counts.push(i32(max_threads));
    return *this;
}

auto Benchmark::get_name() const -> Str
{
    return m_name.as_str();
}

auto Benchmark::get_arg_name(usize idx) const -> Str
{
    ib::assert_(idx < m_arg_names.len(), "Benchmark::get_arg_name: idx(={}) out of range(={})", idx, m_arg_names.len());
    return m_arg_names[idx].as_str();
}

auto Benchmark::args_cnt() const -> i32
{
    if (m_args.is_empty())
    {
        if (m_arg_names.is_empty())
        {
            return -1;
        }
        return i32(m_arg_names.len());
    }
    return i32(m_args[0].len());
}

auto Benchmark::time_unit(TimeUnit default_unit) const -> TimeUnit
{
    return m_use_default_time_unit ? default_unit : m_time_unit;
}

void Benchmark::run(State& state) const
{
    m_fun(state);
}

// MARK: Instance

Instance::Instance(const Benchmark& benchmark, Str function_name, i32 family_idx, i32 per_family_instance_idx,
    Slice<const i64> arg_vals, i32 thread_count, TimeUnit default_time_unit)
    : m_benchmark{&benchmark}
    , m_family_index{family_idx}
    , m_per_family_instance_index{per_family_instance_idx}
    , m_report_mode{benchmark.m_report_mode}
    , m_args{arg_vals}
    , m_time_unit{benchmark.time_unit(default_time_unit)}
    , m_measure_process_cpu_time{benchmark.m_measure_process_cpu_time}
    , m_use_real_time{benchmark.m_use_real_time}
    , m_use_manual_time{benchmark.m_use_manual_time}
    , m_complexity{benchmark.m_complexity}
    , m_complexity_lambda{benchmark.m_complexity_lambda}
    , m_statistics{benchmark.m_statistics.as_slice()}
    , m_repetitions{benchmark.m_repetitions}
    , m_min_time{benchmark.m_min_time}
    , m_min_warmup_time{benchmark.m_min_warmup_time}
    , m_iterations{benchmark.m_iterations}
    , m_threads{thread_count}
    , m_setup{benchmark.m_setup}
    , m_teardown{benchmark.m_teardown}
{
    m_name.function_name = String::from(function_name);

    auto arg_i = usize{0};
    for (const auto x : arg_vals)
    {
        if (!m_name.args.is_empty())
        {
            m_name.args.push('/');
        }

        if (arg_i < benchmark.m_arg_names.len())
        {
            const auto arg_name = benchmark.m_arg_names[arg_i].as_str();
            if (!arg_name.is_empty())
            {
                fmt::write(m_name.args, "{}:", arg_name);
            }
        }

        fmt::write(m_name.args, "{}", x);
        arg_i += 1;
    }

    if (!detail::is_zero(benchmark.m_min_time))
    {
        fmt::write(m_name.min_time, "min_time:{.3}", benchmark.m_min_time);
    }

    if (!detail::is_zero(benchmark.m_min_warmup_time))
    {
        fmt::write(m_name.min_warmup_time, "min_warmup_time:{.3}", benchmark.m_min_warmup_time);
    }

    if (benchmark.m_iterations != 0)
    {
        fmt::write(m_name.iterations, "iterations:{}", benchmark.m_iterations);
    }

    if (benchmark.m_repetitions != 0)
    {
        fmt::write(m_name.repetitions, "repeats:{}", benchmark.m_repetitions);
    }

    if (benchmark.m_measure_process_cpu_time)
    {
        m_name.time_type.push_str("process_time");
    }

    if (benchmark.m_use_manual_time)
    {
        if (!m_name.time_type.is_empty())
        {
            m_name.time_type.push('/');
        }
        m_name.time_type.push_str("manual_time");
    }
    else if (benchmark.m_use_real_time)
    {
        if (!m_name.time_type.is_empty())
        {
            m_name.time_type.push('/');
        }
        m_name.time_type.push_str("real_time");
    }

    if (!benchmark.m_thread_counts.is_empty())
    {
        fmt::write(m_name.threads, "threads:{}", m_threads);
    }
}

void Instance::setup() const
{
    if (m_setup != nullptr)
    {
        const auto st = State{m_name.function_name.as_str(), 1, m_args, 0, m_threads, nullptr, nullptr};
        m_setup(st);
    }
}

void Instance::teardown() const
{
    if (m_teardown != nullptr)
    {
        const auto st = State{m_name.function_name.as_str(), 1, m_args, 0, m_threads, nullptr, nullptr};
        m_teardown(st);
    }
}

// MARK: Filter

namespace detail
{

auto glob_match(Str pattern, Str text) -> bool
{
    constexpr auto NONE = ~usize{0};

    auto p = usize{0};
    auto t = usize{0};

    // the last `*` that was passed, and how much of the text it has been made to cover so far
    auto star = NONE;
    auto mark = usize{0};

    while (t < text.len())
    {
        if (p < pattern.len() && pattern[p] == '*')
        {
            star = p;
            mark = t;
            p += 1;
        }
        else if (p < pattern.len() && (pattern[p] == '?' || pattern[p] == text[t]))
        {
            p += 1;
            t += 1;
        }
        else if (star != NONE)
        {
            // no match this way: let the last `*` cover one more character and try again from there
            mark += 1;
            t = mark;
            p = star + 1;
        }
        else
        {
            return false;
        }
    }

    // the text is used up, what is left of the pattern may only be stars
    while (p < pattern.len() && pattern[p] == '*')
    {
        p += 1;
    }
    return p == pattern.len();
}

}  // namespace detail

auto Filter::parse(Str spec) -> Filter
{
    auto res = Filter{};

    if (!spec.is_empty() && spec[0] == '-')
    {
        res.m_negative = true;
        spec = spec[{1, $}];
    }

    // `all` is how upstream spells "everything"; the empty pattern already is that
    if (spec == "all" && !res.m_negative)
    {
        spec = {};
    }

    res.m_is_glob = spec.contains('*') || spec.contains('?');
    res.m_pattern = String::from(spec);
    return res;
}

auto Filter::matches(Str name) const -> bool
{
    const auto pattern = m_pattern.as_str();

    auto selected = true;
    if (m_is_glob)
    {
        selected = detail::glob_match(pattern, name);
    }
    else if (!pattern.is_empty())
    {
        selected = name.contains(pattern);
    }
    return selected != m_negative;
}

// MARK: Registry

// Registration is cheap and rare, one lock around the families is all the synchronization it needs. It lives
// outside the class so the header does not pull in the mutex.
static auto registry_lock() -> const sync::Mutex&
{
    alignas(sync::Mutex) static u8 storage[sizeof(sync::Mutex)];
    static const auto* mutex = new (storage) sync::Mutex{};
    return *mutex;
}

Registry::Registry() = default;

Registry::~Registry() = default;

auto Registry::global() -> Registry&
{
    // never destroyed: benchmarks register from static initializers and may be listed or run while other
    // statics are torn down, the registry must outlive all of them
    alignas(Registry) static u8 storage[sizeof(Registry)];
    static auto* instance = new (storage) Registry{};
    return *instance;
}

auto Registry::add(Str name, Fun fun) -> Benchmark&
{
    const auto guard = registry_lock().lock();
    auto& family = m_families.push(Box<Benchmark>::new_(name, fun));
    return *family;
}

void Registry::clear()
{
    const auto guard = registry_lock().lock();
    m_families.clear();
    m_families.shrink_to_fit();
}

auto Registry::len() const -> usize
{
    const auto guard = registry_lock().lock();
    return m_families.len();
}

auto Registry::find(Vec<Instance>& out, String& err, TimeUnit default_time_unit, const Filter& filter) const -> bool
{
    // the thread counts of a family that names none
    const i32 one_thread[] = {1};

    auto next_family_index = i32{0};

    const auto guard = registry_lock().lock();
    for (auto family_pos = usize{0}; family_pos < m_families.len(); ++family_pos)
    {
        const auto& family = *m_families[family_pos];

        const auto family_index = next_family_index;
        auto per_family_instance_index = i32{0};

        // a name that was registered before is told apart by a numbered suffix
        auto dup_cnt = usize{0};
        for (auto prev = usize{0}; prev < family_pos; ++prev)
        {
            if (m_families[prev]->m_name == family.m_name)
            {
                dup_cnt += 1;
            }
        }
        auto function_name = family.m_name.clone();
        if (dup_cnt != 0)
        {
            fmt::write(function_name, "#{}", dup_cnt);
        }

        // a family without arguments still runs once, a family that only named its arguments does not run
        const auto has_no_args = family.args_cnt() == -1;
        const auto arg_sets = has_no_args ? usize{1} : family.m_args.len();

        const auto thread_counts =
            family.m_thread_counts.is_empty() ? Slice<const i32>{one_thread} : family.m_thread_counts.as_slice();

        const auto family_size = arg_sets * thread_counts.len();
        if (family_size > MAX_FAMILY_SIZE)
        {
            fmt::write(err, "The number of inputs is very large. {} will be repeated at least {} times.\n",
                function_name, family_size);
        }

        for (auto arg_pos = usize{0}; arg_pos < arg_sets; ++arg_pos)
        {
            const auto arg_vals = has_no_args ? Slice<const i64>{} : family.m_args[arg_pos].as_slice();

            for (const auto num_threads : thread_counts)
            {
                auto instance = Instance{family, function_name.as_str(), family_index, per_family_instance_index,
                    arg_vals, num_threads, default_time_unit};

                const auto full_name = instance.name().str();
                if (full_name.starts_with(DISABLED_PREFIX) || !filter.matches(full_name.as_str()))
                {
                    continue;
                }

                out.push(mem::move(instance));
                per_family_instance_index += 1;

                // the next family index is taken once it is known that this family runs at all
                if (next_family_index == family_index)
                {
                    next_family_index += 1;
                }
            }
        }
    }

    return true;
}

// MARK: free functions

auto register_benchmark(Str name, Fun fun) -> Benchmark&
{
    return Registry::global().add(name, fun);
}

void clear_registered_benchmarks()
{
    Registry::global().clear();
}

auto create_range(i64 lo, i64 hi, i32 multi) -> Vec<i64>
{
    auto res = Vec<i64>{};
    detail::add_range(res, lo, hi, multi);
    return res;
}

auto create_dense_range(i64 start, i64 limit, i32 step) -> Vec<i64>
{
    ib::assert_(start <= limit, "bench::create_dense_range: limit(={}) is below start(={})", limit, start);
    ib::assert_(step > 0, "bench::create_dense_range: step(={}) must be positive", step);

    auto res = Vec<i64>{};
    for (auto x = start; x <= limit; x += step)
    {
        res.push(x);
    }
    return res;
}

}  // namespace ib::bench
