// SPDX-FileCopyrightText: 2026 iFarbod
//
// SPDX-License-Identifier: LicenseRef-Proprietary

// toml: from text to values and structs, and back

#include "ib/alloc.hpp"
#include "ib/collections.hpp"
#include "toml.hpp"

using namespace ib;

struct Target
{
    String name{};
    i32 count = 0;
    Option<f64> ratio{};
    Vec<toml::Value> items{};
    Option<toml::Spanned<toml::Value>> spanned{};
    Option<toml::Datetime> when{};

public:
    template <typename D>
    static auto deserialize(D& des) -> D::template Result<Target>
    {
        auto res = Target{};
        auto fields_res = serde::deserialize_struct(des, serde::StructInfo{"Target"}, serde::field("name", res.name),
            serde::field("count", res.count), serde::field("ratio", res.ratio), serde::field("items", res.items),
            serde::field("spanned", res.spanned), serde::field("when", res.when));
        _TRY(fields_res);
        return res;
    }
};

extern "C" int LLVMFuzzerTestOneInput(const u8* data, usize size)
{
    const auto bytes = Slice<const u8>{data, size};
    IB_DISCARD((toml::from_slice<Target>(bytes)));
    IB_DISCARD((toml::from_slice<collections::BTreeMap<String, Vec<i64>>>(bytes)));

    const auto table = toml::from_slice<toml::Table>(bytes);
    if (table.is_err())
    {
        return 0;
    }
    for (auto pretty = 0; pretty < 2; ++pretty)
    {
        const auto text = pretty == 0 ? toml::to_string(*table.as_ok()) : toml::to_string_pretty(*table.as_ok());
        ib::assert_(text.is_ok(), "it cannot be written");
        const auto again = toml::from_str<toml::Table>(text.as_ok()->as_str());
        ib::assert_(again.is_ok(), "what is written is not TOML: {}", *text.as_ok());
        // a nan is not equal to itself, so the texts are compared
        ib::assert_(again.as_ok()->to_string() == table.as_ok()->to_string(), "it changed: {}", *text.as_ok());
    }
    return 0;
}
