// SPDX-FileCopyrightText: 2026 iFarbod
//
// SPDX-License-Identifier: LicenseRef-Proprietary

#include "ib/io/mod.hpp"
#include "ib/test/test.hpp"

namespace ib::io::test
{

IB_TEST(read)
{
    auto sb = Str{"0123456789"}.as_bytes();

    u8 tmp[4] = {};
    ib::assert_eq(sb.read(tmp).ok(), Option{4UZ});
    ib::assert_eq(Str::from_utf8(tmp), "0123");

    ib::assert_eq(sb.read(tmp).ok(), Option{4UZ});
    ib::assert_eq(Str::from_utf8(tmp), "4567");

    ib::assert_eq(sb.read(tmp).ok(), Option{2UZ});
    ib::assert_eq(Str::from_utf8({tmp, 2}), "89");
}

IB_TEST(read_exact)
{
    auto sb = Str{"0123456789"}.as_bytes();
    auto r = Dyn<Read>{sb};

    u8 tmp[4] = {};
    ib::assert_eq(r.read_exact(tmp).is_ok(), true);
    ib::assert_eq(Str::from_utf8(tmp), "0123");

    ib::assert_eq(r.read_exact(tmp).is_ok(), true);
    ib::assert_eq(Str::from_utf8(tmp), "4567");

    ib::assert_eq(r.read_exact(tmp).is_err(), true);
    ib::assert_eq(Str::from_utf8({tmp, 2}), "89");
}

IB_TEST(read_to_end)
{
    auto sb = Str{"0123456789"}.as_bytes();
    auto r = Dyn<Read>{sb};

    auto v = Vec<u8>{};
    ib::assert_eq(r.read_to_end(v).is_ok(), true);
    ib::assert_eq(Str::from_utf8(v.as_slice()), "0123456789");
}

IB_TEST(read_to_string)
{
    auto sb = Str{"0123456789"}.as_bytes();
    auto r = Dyn<Read>{sb};

    auto str = String{};
    ib::assert_eq(r.read_to_string(str), usize{10});
    ib::assert_eq(str, "0123456789");
}

IB_TEST(write)
{
    u8 buf[32];
    auto out = Slice{buf};

    // Test basic write
    const auto data = Str{"abcd"}.as_bytes();
    ib::assert_eq(out.write(data).ok(), Option{4UZ});
    ib::assert_eq(Str::from_utf8({buf, 4}), "abcd");

    // Test partial write (buffer full)
    {
        auto null_buf = Slice{buf, 0};
        ib::assert_eq(null_buf.write(Str{"x"}.as_bytes()).ok(), Option{0UZ});
    }
}

IB_TEST(write_all)
{
    u8 buf[32];
    auto out = Slice{buf};
    auto w = Dyn<Write>{out};

    // Test write_all writes complete data
    ib::assert_eq(w.write_all(Str{"0123456789"}.as_bytes()).is_ok(), true);
    ib::assert_eq(Str::from_utf8({buf, 10}), "0123456789");

    // Test write_all handles empty data
    ib::assert_eq(w.write_all(Str{}.as_bytes()).is_ok(), true);
}

IB_TEST(write_str)
{
    u8 buf[32];
    auto out = Slice{buf};
    auto w = Dyn<Write>{out};

    // Test write_str
    ib::assert_eq(w.write_str("hello").is_ok(), true);
    ib::assert_eq(Str::from_utf8({buf, 5}), "hello");

    // Test write_str with empty string
    ib::assert_eq(w.write_str("").is_ok(), true);
}

}  // namespace ib::io::test
