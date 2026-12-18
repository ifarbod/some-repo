// SPDX-FileCopyrightText: 2026 iFarbod
//
// SPDX-License-Identifier: LicenseRef-Proprietary

#include "ib/bench/sysinfo.hpp"
#include "ib/test/test.hpp"

namespace ib::bench::test
{

// MARK: the date

static auto date_time(u16 year, u16 month, u16 day, u16 hour, u16 minute, u16 second) -> time::DateTime
{
    return time::DateTime{
        .year = year, .month = month, .day = day, .hour = hour, .minute = minute, .second = second, .micros = 0};
}

IB_TEST(sysinfo_rfc3339_with_a_positive_offset)
{
    const auto local = date_time(2026, 12, 15, 14, 3, 27);
    ib::assert_eq(detail::format_rfc3339(local, 60), Str{"2026-12-15T14:03:27+01:00"});
    ib::assert_eq(detail::format_rfc3339(local, 330), Str{"2026-12-15T14:03:27+05:30"});
}

IB_TEST(sysinfo_rfc3339_with_a_negative_offset)
{
    const auto local = date_time(2026, 1, 2, 3, 4, 5);
    ib::assert_eq(detail::format_rfc3339(local, -480), Str{"2026-01-02T03:04:05-08:00"});
    ib::assert_eq(detail::format_rfc3339(local, -210), Str{"2026-01-02T03:04:05-03:30"});
}

IB_TEST(sysinfo_rfc3339_at_utc)
{
    const auto local = date_time(1999, 12, 31, 23, 59, 59);
    ib::assert_eq(detail::format_rfc3339(local, 0), Str{"1999-12-31T23:59:59+00:00"});
}

IB_TEST(sysinfo_utc_offset_within_a_day)
{
    const auto utc = date_time(2026, 6, 10, 12, 0, 0);
    ib::assert_eq(detail::utc_offset_minutes(date_time(2026, 6, 10, 14, 0, 0), utc), 120);
    ib::assert_eq(detail::utc_offset_minutes(date_time(2026, 6, 10, 7, 30, 0), utc), -270);
    ib::assert_eq(detail::utc_offset_minutes(utc, utc), 0);
}

IB_TEST(sysinfo_utc_offset_across_midnight)
{
    // 23:30 UTC is already the next day two hours to the east, and still the day before to the west of 00:30
    ib::assert_eq(detail::utc_offset_minutes(date_time(2026, 6, 11, 1, 30, 0), date_time(2026, 6, 10, 23, 30, 0)), 120);
    ib::assert_eq(
        detail::utc_offset_minutes(date_time(2026, 6, 10, 19, 30, 0), date_time(2026, 6, 11, 0, 30, 0)), -300);
}

IB_TEST(sysinfo_utc_offset_across_a_year_and_a_leap_day)
{
    ib::assert_eq(detail::utc_offset_minutes(date_time(2027, 1, 1, 0, 30, 0), date_time(2026, 12, 31, 23, 30, 0)), 60);
    ib::assert_eq(detail::utc_offset_minutes(date_time(2028, 3, 1, 0, 0, 0), date_time(2028, 2, 29, 23, 0, 0)), 60);
    ib::assert_eq(detail::utc_offset_minutes(date_time(2027, 3, 1, 0, 0, 0), date_time(2027, 2, 28, 23, 0, 0)), 60);
}

IB_TEST(sysinfo_local_date_time_has_the_rfc3339_shape)
{
    const auto now = bench::local_date_time_string();
    ib::assert_eq(now.len(), 25U);

    const auto s = now.as_str();
    ib::assert_eq(s[4], '-');
    ib::assert_eq(s[7], '-');
    ib::assert_eq(s[10], 'T');
    ib::assert_eq(s[13], ':');
    ib::assert_eq(s[16], ':');
    ib::assert_(s[19] == '+' || s[19] == '-', "the offset starts with its sign");
    ib::assert_eq(s[22], ':');

    // the offsets in use range from -12:00 to +14:00
    const auto hours = s[{20, 22}].parse<i32>();
    ib::assert_(hours.is_some(), "the hours of the offset are a number");
    ib::assert_le(*hours, 14);
}

// MARK: the Linux file formats

IB_TEST(sysinfo_counts_the_cpus_of_a_cpu_map)
{
    ib::assert_eq(detail::count_set_bits_in_cpu_map("1"), 1);
    ib::assert_eq(detail::count_set_bits_in_cpu_map("3"), 2);
    ib::assert_eq(detail::count_set_bits_in_cpu_map("ff"), 8);
    ib::assert_eq(detail::count_set_bits_in_cpu_map("FF"), 8);
    ib::assert_eq(detail::count_set_bits_in_cpu_map("0000ffff"), 16);
    ib::assert_eq(detail::count_set_bits_in_cpu_map("00000000,0000ff00"), 8);
    ib::assert_eq(detail::count_set_bits_in_cpu_map("ffffffff,ffffffff,00000001"), 65);
    ib::assert_eq(detail::count_set_bits_in_cpu_map("0"), 0);
    ib::assert_eq(detail::count_set_bits_in_cpu_map(""), 0);
    ib::assert_eq(detail::count_set_bits_in_cpu_map("5\n"), 2);
}

IB_TEST(sysinfo_parses_cache_sizes)
{
    ib::assert_eq(detail::parse_cache_size("32K"), Option<i32>{32 * 1024});
    ib::assert_eq(detail::parse_cache_size("1024K"), Option<i32>{1024 * 1024});
    ib::assert_eq(detail::parse_cache_size("16M"), Option<i32>{16 * 1024 * 1024});
    ib::assert_eq(detail::parse_cache_size("512"), Option<i32>{512});
    ib::assert_eq(detail::parse_cache_size(" 48K\n"), Option<i32>{48 * 1024});
}

IB_TEST(sysinfo_rejects_what_is_not_a_cache_size)
{
    ib::assert_(detail::parse_cache_size("").is_none(), "nothing is not a size");
    ib::assert_(detail::parse_cache_size("K").is_none(), "a unit alone is not a size");
    ib::assert_(detail::parse_cache_size("12G").is_none(), "G is not a unit the kernel uses here");
    ib::assert_(detail::parse_cache_size("-4K").is_none(), "a size is not negative");
    ib::assert_(detail::parse_cache_size("4 K").is_none(), "the unit follows the number directly");
    ib::assert_(detail::parse_cache_size("99999999999K").is_none(), "a size that does not fit is rejected");
}

IB_TEST(sysinfo_finds_values_in_cpuinfo)
{
    const auto text = Str{"processor\t: 0\n"
                          "vendor_id\t: GenuineIntel\n"
                          "model name\t: Some CPU @ 3.60GHz\n"
                          "cpu MHz\t\t: 3600.123\n"
                          "cache size\t: 8192 KB\n"
                          "\n"
                          "processor\t: 1\n"
                          "cpu MHz\t\t: 1200.000\n"};

    ib::assert_eq(detail::find_cpuinfo_value(text, "model name"), Option<Str>{"Some CPU @ 3.60GHz"});
    ib::assert_eq(detail::find_cpuinfo_value(text, "vendor_id"), Option<Str>{"GenuineIntel"});

    // the first processor is the one that counts
    ib::assert_eq(detail::find_cpuinfo_value(text, "cpu MHz"), Option<Str>{"3600.123"});
    ib::assert_eq(detail::find_cpuinfo_value(text, "processor"), Option<Str>{"0"});
}

IB_TEST(sysinfo_cpuinfo_keys_ignore_case_and_match_whole_keys)
{
    const auto text = Str{"CPU MHz extra : 1\n"
                          "Cpu Mhz : 2400\n"
                          "bogomips: 4800.00\n"};

    ib::assert_eq(detail::find_cpuinfo_value(text, "cpu MHz"), Option<Str>{"2400"});
    ib::assert_eq(detail::find_cpuinfo_value(text, "bogomips"), Option<Str>{"4800.00"});
    ib::assert_(detail::find_cpuinfo_value(text, "model name").is_none(), "a key that is not there is not found");
    ib::assert_(detail::find_cpuinfo_value("", "cpu MHz").is_none(), "an empty text has no keys");
    ib::assert_(detail::find_cpuinfo_value("cpu MHz", "cpu MHz").is_none(), "a key without a colon has no value");
}

// MARK: this machine

IB_TEST(sysinfo_this_machine_has_a_cpu)
{
    const auto& cpu = CpuInfo::get();
    ib::assert_ge(cpu.num_cpus, 1);

    // unknown is 0, and no CPU runs at a negative frequency
    ib::assert_ge(cpu.cycles_per_second, 0.0);

    for (const auto& cache : cpu.caches)
    {
        ib::assert_ge(cache.level, 1);
        ib::assert_gt(cache.size, 0);
        ib::assert_ge(cache.num_sharing, 0);
        ib::assert_(!cache.type.is_empty(), "a cache has a type");
    }
    for (const auto load : cpu.load_avg)
    {
        ib::assert_ge(load, 0.0);
    }
}

IB_TEST(sysinfo_is_asked_for_once)
{
    ib::assert_(&CpuInfo::get() == &CpuInfo::get(), "the CPU information is cached");
    ib::assert_(&SystemInfo::get() == &SystemInfo::get(), "the system information is cached");
}

IB_TEST(sysinfo_query_agrees_with_the_cache)
{
    const auto cpu = CpuInfo::query();
    ib::assert_eq(cpu.num_cpus, CpuInfo::get().num_cpus);
    ib::assert_eq(cpu.name, CpuInfo::get().name);
    ib::assert_eq(cpu.caches.len(), CpuInfo::get().caches.len());

    const auto system = SystemInfo::query();
    ib::assert_eq(system.name, SystemInfo::get().name);
}

}  // namespace ib::bench::test
