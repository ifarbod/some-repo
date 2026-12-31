// SPDX-FileCopyrightText: 2026 iFarbod
//
// SPDX-License-Identifier: LicenseRef-Proprietary

// json5: from text to types of every kind, and back

#include "ib/alloc.hpp"
#include "ib/collections.hpp"
#include "json5.hpp"

using namespace ib;
using collections::BTreeMap;

struct Tree
{
    String name{};
    char32_t tag = U'a';
    Option<f64> ratio{};
    Vec<Option<i32>> items{};
    Tuple<bool, f32> pair{};
    Array<u8, 2> bytes{};
    BTreeMap<i64, String> numbers{};
    BTreeMap<String, Vec<Tree>> children{};
    Option<Box<Tree>> next{};

public:
    void serialize(auto& ser) const
    {
        auto obj = ser.serialize_obj();
        obj.serialize_entry("name", name);
        obj.serialize_entry("tag", tag);
        obj.serialize_entry("ratio", ratio);
        obj.serialize_entry("items", items);
        obj.serialize_entry("pair", pair);
        obj.serialize_entry("bytes", bytes);
        obj.serialize_entry("numbers", numbers);
        obj.serialize_entry("children", children);
        obj.serialize_entry("next", next);
    }

    template <typename D>
    static auto deserialize(D& des) -> D::template Result<Tree>
    {
        auto res = Tree{};
        _TRY(serde::deserialize_struct(des, serde::StructInfo{"Tree"}, serde::field("name", res.name).with_default(),
            serde::field("tag", res.tag).with_default(), serde::field("ratio", res.ratio),
            serde::field("items", res.items).with_default(), serde::field("pair", res.pair).with_default(),
            serde::field("bytes", res.bytes).with_default(), serde::field("numbers", res.numbers).with_default(),
            serde::field("children", res.children).with_default(), serde::field("next", res.next)));
        return res;
    }
};

/// what is written can be read, and is the same text again
template <typename T>
static void check(Str text)
{
    const auto val = json5::from_str<T>(text);
    if (val.is_err())
    {
        IB_DISCARD(string::format("{}", *val.as_err()));
        return;
    }
    const auto out = json5::to_string(*val.as_ok());
    if (out.is_err())
    {
        return;
    }
    const auto again = json5::from_str<T>(out.as_ok()->as_str());
    ib::assert_(again.is_ok(), "it cannot be read: {}", *out.as_ok());
    ib::assert_(json5::to_string(*again.as_ok()).unwrap() == *out.as_ok(), "it changed: {}", *out.as_ok());
}

extern "C" int LLVMFuzzerTestOneInput(const u8* data, usize size)
{
    if (str::validate_utf8(Slice<const u8>{data, size}))
    {
        return 0;
    }
    const auto text = Str{reinterpret_cast<const char*>(data), size};
    check<Tree>(text);
    check<Vec<Tree>>(text);
    check<BTreeMap<String, Tree>>(text);
    check<BTreeMap<i32, Vec<f64>>>(text);
    check<BTreeMap<bool, Tuple<i32, String>>>(text);
    check<BTreeMap<char32_t, Vec<Option<u64>>>>(text);
    check<serde::i128>(text);
    check<serde::u128>(text);
    check<f32>(text);
    check<String>(text);
    check<char32_t>(text);
    check<Unit>(text);
    return 0;
}
