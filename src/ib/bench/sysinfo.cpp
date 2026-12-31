// Copyright 2015 Google Inc. All rights reserved.
// SPDX-License-Identifier: Apache-2.0
//
// SPDX-FileCopyrightText: 2026 iFarbod
// Modified: ported from Google Benchmark's src/sysinfo.cc and the date string of src/timers.cc to the ib
// standard library (no STL). The CPU name is an addition, and nothing is estimated: a value the system does not
// provide stays unknown. See docs/THIRD_PARTY.md.

#include "ib/bench/sysinfo.hpp"

#include "ib/fs.hpp"
#include "ib/macros.hpp"

#if OS(WINDOWS)
#include <Windows.h>
#else
#include <stdlib.h>
#include <unistd.h>
#endif

// Fil-C denies the personality syscall outright instead of failing it
#if OS(LINUX) && !defined(__FILC__)
#include <sys/personality.h>
#endif

#if OS(MACOS) || OS(IOS) || OS(FREEBSD)
#include <sys/sysctl.h>
#include <sys/types.h>
#endif

#if (ARCH(AMD64) || ARCH(I386)) && COMPILER(MSVC) && !COMPILER(CLANG)
#include <intrin.h>
#endif

namespace ib::bench
{

// MARK: helpers that do not depend on the platform

namespace detail
{

// days since 1970-01-01 of a date in the proleptic Gregorian calendar
static auto days_from_civil(i64 y, i64 m, i64 d) -> i64
{
    y -= m <= 2 ? 1 : 0;
    const auto era = (y >= 0 ? y : y - 399) / 400;
    const auto yoe = y - era * 400;
    const auto doy = (153 * (m + (m > 2 ? -3 : 9)) + 2) / 5 + d - 1;
    const auto doe = yoe * 365 + yoe / 4 - yoe / 100 + doy;
    return era * 146097 + doe - 719468;
}

static auto minutes_of(const time::DateTime& t) -> i64
{
    return (days_from_civil(t.year, t.month, t.day) * 24 + t.hour) * 60 + t.minute;
}

auto utc_offset_minutes(const time::DateTime& local, const time::DateTime& utc) -> i32
{
    return i32(minutes_of(local) - minutes_of(utc));
}

auto format_rfc3339(const time::DateTime& local, i32 offset_minutes) -> String
{
    const auto sign = offset_minutes < 0 ? '-' : '+';
    const auto abs_minutes = u32(offset_minutes < 0 ? -offset_minutes : offset_minutes);

    auto res = String{};
    fmt::write(res, "{04}-{02}-{02}T{02}:{02}:{02}{}{02}:{02}", local.year, local.month, local.day, local.hour,
        local.minute, local.second, sign, abs_minutes / 60, abs_minutes % 60);
    return res;
}

static auto hex_digit(char c) -> Option<u32>
{
    if (c >= '0' && c <= '9')
    {
        return u32(c - '0');
    }
    if (c >= 'a' && c <= 'f')
    {
        return u32(c - 'a') + 10;
    }
    if (c >= 'A' && c <= 'F')
    {
        return u32(c - 'A') + 10;
    }
    return {};
}

auto count_set_bits_in_cpu_map(Str val) -> i32
{
    // the bits each hexadecimal digit has set
    constexpr i32 BITS[16] = {0, 1, 1, 2, 1, 2, 2, 3, 1, 2, 2, 3, 2, 3, 3, 4};

    auto total = i32{0};
    for (auto i = usize{0}; i < val.len(); ++i)
    {
        // the words of the map are separated by commas, anything else that is not a digit ends the map
        if (const auto digit = hex_digit(val[i]))
        {
            total += BITS[*digit];
        }
        else if (val[i] != ',')
        {
            break;
        }
    }
    return total;
}

auto parse_cache_size(Str val) -> Option<i32>
{
    val = val.trim();
    if (val.is_empty())
    {
        return {};
    }

    auto scale = i64{1};
    const auto last = val[val.len() - 1];
    if (last == 'K')
    {
        scale = 1024;
        val = val[{0, val.len() - 1}];
    }
    else if (last == 'M')
    {
        scale = 1024 * 1024;
        val = val[{0, val.len() - 1}];
    }

    auto digits = i64{0};
    if (val.is_empty())
    {
        return {};
    }
    for (auto i = usize{0}; i < val.len(); ++i)
    {
        const auto c = val[i];
        if (c < '0' || c > '9' || digits > num::I32::MAX)
        {
            return {};
        }
        digits = digits * 10 + (c - '0');
    }

    const auto bytes = digits * scale;
    if (bytes > num::I32::MAX)
    {
        return {};
    }
    return i32(bytes);
}

static auto lower(char c) -> char
{
    return (c >= 'A' && c <= 'Z') ? char(c - 'A' + 'a') : c;
}

static auto starts_with_ignoring_case(Str s, Str prefix) -> bool
{
    if (s.len() < prefix.len())
    {
        return false;
    }
    for (auto i = usize{0}; i < prefix.len(); ++i)
    {
        if (lower(s[i]) != lower(prefix[i]))
        {
            return false;
        }
    }
    return true;
}

auto find_cpuinfo_value(Str text, Str key) -> Option<Str>
{
    while (!text.is_empty())
    {
        const auto line_rest = text.split_once('\n').unwrap_or({text, Str{}});
        const auto line = line_rest.get<0>();
        const auto rest = line_rest.get<1>();
        text = rest;

        if (!starts_with_ignoring_case(line, key))
        {
            continue;
        }
        // the key has to end where the padding before the colon starts, "cpu MHz" is not "cpu MHz extra"
        const auto after_key = line[{key.len(), $}].trim_start();
        if (after_key.is_empty() || after_key[0] != ':')
        {
            continue;
        }
        return after_key[{1, $}].trim();
    }
    return {};
}

}  // namespace detail

auto local_date_time_string() -> String
{
    const auto now = time::SystemTime::now();
    const auto local = time::DateTime::from_local(now);
    const auto utc = time::DateTime::from_utc(now);
    return detail::format_rfc3339(local, detail::utc_offset_minutes(local, utc));
}

// MARK: the name of the CPU, from the CPU itself

#if ARCH(AMD64) || ARCH(I386)

static void cpuid(u32 leaf, u32 regs[4])
{
#if COMPILER(MSVC) && !COMPILER(CLANG)
    int out[4] = {};
    __cpuid(out, int(leaf));
    for (auto i = 0; i < 4; ++i)
    {
        regs[i] = u32(out[i]);
    }
#else
    __asm__("cpuid" : "=a"(regs[0]), "=b"(regs[1]), "=c"(regs[2]), "=d"(regs[3]) : "0"(leaf), "2"(0U));
#endif
}

// the brand string an x86 CPU carries in the three leaves from 0x80000002
static auto cpu_brand_string() -> String
{
    constexpr auto FIRST_EXTENDED_LEAF = 0x80000000U;
    constexpr auto FIRST_BRAND_LEAF = 0x80000002U;
    constexpr auto LAST_BRAND_LEAF = 0x80000004U;

    u32 regs[4] = {};
    cpuid(FIRST_EXTENDED_LEAF, regs);
    if (regs[0] < LAST_BRAND_LEAF)
    {
        return {};
    }

    char brand[49] = {};
    auto pos = usize{0};
    for (auto leaf = FIRST_BRAND_LEAF; leaf <= LAST_BRAND_LEAF; ++leaf)
    {
        cpuid(leaf, regs);
        for (const auto reg : regs)
        {
            for (auto byte = 0U; byte < 4; ++byte)
            {
                brand[pos++] = char((reg >> (byte * 8)) & 0xFFU);
            }
        }
    }
    return String::from(Str::from_cstr(brand).trim());
}

#else

static auto cpu_brand_string() -> String
{
    return {};
}

#endif

// MARK: Windows

#if OS(WINDOWS)

static constexpr char CPU_KEY[] = "HARDWARE\\DESCRIPTION\\System\\CentralProcessor\\0";

static auto registry_dword(const char* key, const char* value) -> Option<u32>
{
    auto data = ::DWORD{0};
    auto size = ::DWORD{sizeof(data)};
    const auto status = ::RegGetValueA(HKEY_LOCAL_MACHINE, key, value, RRF_RT_REG_DWORD, nullptr, &data, &size);
    if (status != ERROR_SUCCESS)
    {
        return {};
    }
    return u32(data);
}

static auto registry_string(const char* key, const char* value) -> String
{
    char buf[256] = {};
    auto size = ::DWORD{sizeof(buf) - 1};
    const auto status = ::RegGetValueA(HKEY_LOCAL_MACHINE, key, value, RRF_RT_REG_SZ, nullptr, buf, &size);
    if (status != ERROR_SUCCESS)
    {
        return {};
    }
    return String::from(Str::from_cstr(buf).trim());
}

static auto count_bits(u64 mask) -> i32
{
    auto cnt = i32{0};
    for (; mask != 0; mask &= mask - 1)
    {
        cnt += 1;
    }
    return cnt;
}

static auto cache_sizes() -> Vec<CpuInfo::CacheInfo>
{
    using PInfo = ::SYSTEM_LOGICAL_PROCESSOR_INFORMATION;

    auto res = Vec<CpuInfo::CacheInfo>{};

    // the first call only says how large the buffer has to be
    auto byte_len = ::DWORD{0};
    ::GetLogicalProcessorInformation(nullptr, &byte_len);
    const auto count = usize{byte_len} / sizeof(PInfo);
    if (count == 0)
    {
        return res;
    }

    auto buf = Vec<PInfo>::with_capacity(count);
    buf.set_len(count);
    if (!::GetLogicalProcessorInformation(buf.as_mut_ptr(), &byte_len))
    {
        return res;
    }

    for (const auto& info : buf.as_slice()[{0, usize{byte_len} / sizeof(PInfo)}])
    {
        if (info.Relationship != ::RelationCache)
        {
            continue;
        }
        // every core lists its caches: only the ones of CPU 0 are taken, so that none shows up twice
        const auto mask = u64{info.ProcessorMask};
        if ((mask & 1U) == 0)
        {
            continue;
        }

        auto cache = CpuInfo::CacheInfo{};
        cache.num_sharing = count_bits(mask);
        cache.level = i32(info.Cache.Level);
        cache.size = i32(info.Cache.Size);
        switch (info.Cache.Type)
        {
            case ::CacheUnified:
                cache.type = String::from("Unified");
                break;
            case ::CacheInstruction:
                cache.type = String::from("Instruction");
                break;
            case ::CacheData:
                cache.type = String::from("Data");
                break;
            case ::CacheTrace:
                cache.type = String::from("Trace");
                break;
            default:
                cache.type = String::from("Unknown");
                break;
        }
        res.push(mem::move(cache));
    }
    return res;
}

auto CpuInfo::query() -> CpuInfo
{
    auto res = CpuInfo{};

    auto sysinfo = ::SYSTEM_INFO{};
    ::GetSystemInfo(&sysinfo);
    res.num_cpus = cmp::max(i32(sysinfo.dwNumberOfProcessors), 1);

    res.name = cpu_brand_string();
    if (res.name.is_empty())
    {
        res.name = registry_string(CPU_KEY, "ProcessorNameString");
    }

    if (const auto mhz = registry_dword(CPU_KEY, "~MHz"))
    {
        res.cycles_per_second = f64(*mhz) * 1e6;
    }

    res.caches = cache_sizes();
    return res;
}

auto SystemInfo::query() -> SystemInfo
{
    auto res = SystemInfo{};

    char hostname[MAX_COMPUTERNAME_LENGTH + 1] = {};
    auto len = ::DWORD{sizeof(hostname)};
    if (::GetComputerNameA(hostname, &len))
    {
        res.name = String::from(Str{hostname, usize{len}});
    }
    return res;
}

#else

// MARK: POSIX

// the text of a small file, without the white space around it. Empty when it cannot be read.
[[maybe_unused]]
static auto read_text(Str path) -> String
{
    auto bytes_res = fs::read(path);
    if (!bytes_res)
    {
        return {};
    }
    const auto bytes = bytes_res.unwrap_unchecked();
    return String::from(Str::from_utf8(bytes.as_slice()).trim());
}

#if OS(MACOS) || OS(IOS) || OS(FREEBSD)

static auto sysctl_integer(const char* name) -> Option<i64>
{
    // the value is an int or a 64-bit integer, the size says which
    auto buf = i64{0};
    auto len = sizeof(buf);
    if (::sysctlbyname(name, &buf, &len, nullptr, 0) != 0)
    {
        return {};
    }
    if (len == sizeof(i32))
    {
        auto val = i32{0};
        __builtin_memcpy(&val, &buf, sizeof(val));
        return i64{val};
    }
    if (len == sizeof(i64))
    {
        return buf;
    }
    return {};
}

static auto sysctl_string(const char* name) -> String
{
    char buf[256] = {};
    auto len = sizeof(buf) - 1;
    if (::sysctlbyname(name, buf, &len, nullptr, 0) != 0)
    {
        return {};
    }
    return String::from(Str::from_cstr(buf).trim());
}

#endif

#if OS(LINUX)

static auto linux_scaling(i32 num_cpus) -> CpuInfo::Scaling
{
    // CPUfreq shows the governor of every CPU as a file. Where no such file can be read, nothing is known.
    auto readable = false;
    for (auto cpu = i32{0}; cpu < num_cpus; ++cpu)
    {
        const auto path = string::format("/sys/devices/system/cpu/cpu{}/cpufreq/scaling_governor", cpu);
        const auto governor = read_text(path.as_str());
        if (governor.is_empty())
        {
            continue;
        }
        readable = true;
        if (governor != Str{"performance"})
        {
            return CpuInfo::Scaling::Enabled;
        }
    }
    return readable ? CpuInfo::Scaling::Disabled : CpuInfo::Scaling::Unknown;
}

static auto linux_cycles_per_second(CpuInfo::Scaling scaling) -> f64
{
    // The files hold kHz. The TSC frequency is the most trustworthy one. Without scaling the current frequency
    // is the frequency, with it the maximum is what a busy CPU runs at.
    const Str files[] = {
        "/sys/devices/system/cpu/cpu0/tsc_freq_khz",
        scaling == CpuInfo::Scaling::Disabled ? Str{"/sys/devices/system/cpu/cpu0/cpufreq/scaling_cur_freq"} : Str{},
        "/sys/devices/system/cpu/cpu0/cpufreq/cpuinfo_max_freq",
    };
    for (const auto file : files)
    {
        if (file.is_empty())
        {
            continue;
        }
        if (const auto khz = read_text(file).parse<f64>())
        {
            if (*khz > 0.0)
            {
                return *khz * 1000.0;
            }
        }
    }

    const auto cpuinfo = read_text("/proc/cpuinfo");
    if (const auto mhz_text = detail::find_cpuinfo_value(cpuinfo.as_str(), "cpu MHz"))
    {
        if (const auto mhz = mhz_text->parse<f64>())
        {
            if (*mhz > 0.0)
            {
                return *mhz * 1e6;
            }
        }
    }
    return 0.0;
}

static auto linux_cache_sizes() -> Vec<CpuInfo::CacheInfo>
{
    auto res = Vec<CpuInfo::CacheInfo>{};
    for (auto idx = 0;; ++idx)
    {
        const auto dir = string::format("/sys/devices/system/cpu/cpu0/cache/index{}/", idx);
        const auto file = [&](Str name)
        {
            auto path = dir.clone();
            path.push_str(name);
            return read_text(path.as_str());
        };

        const auto size = detail::parse_cache_size(file("size").as_str());
        if (size.is_none())
        {
            break;
        }

        auto cache = CpuInfo::CacheInfo{};
        cache.size = *size;
        cache.type = file("type");
        cache.level = file("level").parse<i32>().unwrap_or(0);
        cache.num_sharing = detail::count_set_bits_in_cpu_map(file("shared_cpu_map").as_str());
        res.push(mem::move(cache));
    }
    return res;
}

#endif

#if OS(MACOS) || OS(IOS)

static auto macos_cache_sizes() -> Vec<CpuInfo::CacheInfo>
{
    // how many logical CPUs share a cache of each level: memory, L1, L2, L3
    u64 cache_counts[8] = {};
    auto len = sizeof(cache_counts);
    if (::sysctlbyname("hw.cacheconfig", cache_counts, &len, nullptr, 0) != 0)
    {
        len = 0;
    }
    const auto sharing = [&](usize level) -> i32 { return level < len / sizeof(u64) ? i32(cache_counts[level]) : 0; };

    struct Case
    {
        const char* name;
        Str type;
        i32 level;
    };
    const Case cases[] = {
        {"hw.l1dcachesize", "Data", 1},
        {"hw.l1icachesize", "Instruction", 1},
        {"hw.l2cachesize", "Unified", 2},
        {"hw.l3cachesize", "Unified", 3},
    };

    auto res = Vec<CpuInfo::CacheInfo>{};
    for (const auto& c : cases)
    {
        const auto size = sysctl_integer(c.name);
        if (size.is_none() || *size <= 0)
        {
            continue;
        }
        auto cache = CpuInfo::CacheInfo{};
        cache.type = String::from(c.type);
        cache.level = c.level;
        cache.size = i32(*size);
        cache.num_sharing = sharing(usize(c.level));
        res.push(mem::move(cache));
    }
    return res;
}

#endif

static auto posix_load_avg() -> Vec<f64>
{
    auto res = Vec<f64>{};
#if (OS(LINUX) || OS(MACOS) || OS(FREEBSD) || OS(OPENBSD) || OS(NETBSD) || OS(DRAGONFLY)) && \
    !(OS(ANDROID) && __ANDROID_API__ < 29)
    constexpr auto MAX_SAMPLES = 3;
    f64 samples[MAX_SAMPLES] = {};
    const auto nelem = ::getloadavg(samples, MAX_SAMPLES);
    for (auto i = 0; i < nelem; ++i)
    {
        res.push(samples[i]);
    }
#endif
    return res;
}

auto CpuInfo::query() -> CpuInfo
{
    auto res = CpuInfo{};

#if defined(_SC_NPROCESSORS_ONLN)
    res.num_cpus = cmp::max(i32(::sysconf(_SC_NPROCESSORS_ONLN)), 1);
#endif

    res.name = cpu_brand_string();
    res.load_avg = posix_load_avg();

#if OS(LINUX)
    if (res.name.is_empty())
    {
        const auto cpuinfo = read_text("/proc/cpuinfo");
        if (const auto model = detail::find_cpuinfo_value(cpuinfo.as_str(), "model name"))
        {
            res.name = String::from(*model);
        }
    }
    res.scaling = linux_scaling(res.num_cpus);
    res.cycles_per_second = linux_cycles_per_second(res.scaling);
    res.caches = linux_cache_sizes();
#elif OS(MACOS) || OS(IOS)
    if (res.name.is_empty())
    {
        res.name = sysctl_string("machdep.cpu.brand_string");
    }
    if (const auto hz = sysctl_integer("hw.cpufrequency"))
    {
        res.cycles_per_second = f64(*hz);
    }
    res.caches = macos_cache_sizes();
#elif OS(FREEBSD)
    if (res.name.is_empty())
    {
        res.name = sysctl_string("hw.model");
    }
    if (const auto hz = sysctl_integer("machdep.tsc_freq"))
    {
        res.cycles_per_second = f64(*hz);
    }
#endif

    return res;
}

auto SystemInfo::query() -> SystemInfo
{
    auto res = SystemInfo{};

    char hostname[256] = {};
    if (::gethostname(hostname, sizeof(hostname) - 1) == 0)
    {
        res.name = String::from(Str::from_cstr(hostname));
    }

#if OS(LINUX) && !defined(__FILC__)
    // asking for the personality 0xffffffff only reads it
    constexpr auto QUERY = 0xFFFFFFFFUL;
    const auto personality = ::personality(QUERY);
    if (personality != -1)
    {
        res.aslr = (personality & ADDR_NO_RANDOMIZE) != 0 ? Aslr::Disabled : Aslr::Enabled;
    }
#endif

    return res;
}

#endif

// MARK: the cached instances

auto CpuInfo::get() -> const CpuInfo&
{
    static const auto info = CpuInfo::query();
    return info;
}

auto SystemInfo::get() -> const SystemInfo&
{
    static const auto info = SystemInfo::query();
    return info;
}

}  // namespace ib::bench
