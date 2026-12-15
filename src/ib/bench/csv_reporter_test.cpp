// SPDX-FileCopyrightText: 2026 iFarbod
//
// SPDX-License-Identifier: LicenseRef-Proprietary

#include "ib/bench/csv_reporter.hpp"
#include "ib/test/test.hpp"

namespace ib::bench::test
{

static auto csv_escaped(Str s) -> String
{
    auto res = String{};
    detail::append_csv_escaped(res, s);
    return res;
}

IB_TEST(csv_escape_quotes_every_field)
{
    ib::assert_eq(csv_escaped(""), Str{"\"\""});
    ib::assert_eq(csv_escaped("BM_x"), Str{"\"BM_x\""});
    ib::assert_eq(csv_escaped("alloc/vec/push/4096"), Str{"\"alloc/vec/push/4096\""});
}

IB_TEST(csv_escape_doubles_quotes)
{
    ib::assert_eq(csv_escaped("say \"hi\""), Str{"\"say \"\"hi\"\"\""});
    ib::assert_eq(csv_escaped("\""), Str{"\"\"\"\""});
}

IB_TEST(csv_escape_keeps_commas_and_newlines_inside_the_quotes)
{
    // RFC 4180: inside quotes a comma and a line break are part of the field
    ib::assert_eq(csv_escaped("a,b"), Str{"\"a,b\""});
    ib::assert_eq(csv_escaped("a\nb"), Str{"\"a\nb\""});
}

}  // namespace ib::bench::test
