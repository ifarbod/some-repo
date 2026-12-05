// SPDX-FileCopyrightText: 2026 iFarbod
//
// SPDX-License-Identifier: LicenseRef-Proprietary

#include "ib/io/buf.hpp"

#include "ib/test/test.hpp"

namespace ib::io::test
{

IB_TEST(buf_read)
{
    auto buf = Str{"0123456789"}.as_bytes();
    auto dyn_read = Dyn<Read>{buf};
    auto buf_read = BufReader<Dyn<Read>>::new_(dyn_read);

    // read
    {
        u8 tmp[4] = {};
        ib::assert_eq(buf_read.read(tmp).ok(), Option{4UZ});
        ib::assert_eq(Str::from_utf8(tmp), "0123");

        ib::assert_eq(buf_read.read(tmp).ok(), Option{4UZ});
        ib::assert_eq(Str::from_utf8(tmp), "4567");

        ib::assert_eq(buf_read.read(tmp).ok(), Option{2UZ});
        ib::assert_eq(Str::from_utf8({tmp, 2}), "89");
    }
}

IB_TEST(buf_write)
{
    auto buf = Vec<u8>::with_capacity(256);
    auto dyn_write = Dyn<Write>{buf};
    auto buf_write = BufWriter<Dyn<Write>>::new_(dyn_write);

    ib::assert_eq(buf_write.write(Str{"0123"}.as_bytes()).ok(), Option{4UZ});
    ib::assert_eq(buf.len(), 0U);

    ib::assert_eq(buf_write.flush().is_ok(), true);
    ib::assert_eq(Str::from_utf8(buf.as_slice()), "0123");

    ib::assert_eq(buf_write.write(Str{"4567"}.as_bytes()).ok(), Option{4UZ});
    ib::assert_eq(buf_write.flush().is_ok(), true);
    ib::assert_eq(Str::from_utf8(buf.as_slice()), "01234567");

    ib::assert_eq(buf_write.flush().is_ok(), true);
    ib::assert_eq(Str::from_utf8(buf.as_slice()), "01234567");
}

}  // namespace ib::io::test
