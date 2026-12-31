// SPDX-FileCopyrightText: 2026 iFarbod
//
// SPDX-License-Identifier: LicenseRef-Proprietary

#include "ib/test/test.hpp"
#include "serde_toml.hpp"

namespace ib::serde_toml::test
{

IB_TEST(forwards_to_toml)
{
    static_assert(trait::same_<de::Error, toml::de::Error>);
    static_assert(trait::same_<ser::Error, toml::ser::Error>);

    const auto table = serde_toml::from_str<Table>("a = [1, 2]\n").unwrap();
    ib::assert_eq(table, toml::from_slice<Table>(Str{"a = [1, 2]"}.as_bytes()).unwrap());
    ib::assert_eq(serde_toml::to_string(table).unwrap(), "a = [1, 2]\n");
    ib::assert_eq(serde_toml::to_string_pretty(table).unwrap(), "a = [\n    1,\n    2,\n]\n");
    ib::assert_eq(serde_toml::from_str<Table>("a = ").is_err(), true);
}

}  // namespace ib::serde_toml::test
