// Copyright (c) Individual contributors to toml-rs
// SPDX-License-Identifier: MIT OR Apache-2.0
//
// SPDX-FileCopyrightText: 2026 iFarbod
// Modified: ported from toml-rs' crates/{toml,toml_edit}/tests/serde/ser_tables_last.rs to the ib standard library (no STL).
// See docs/THIRD_PARTY.md.

namespace ib::IB_TOML_CRATE::test::ser_tables_last
{

static void t(const auto& val)
{
    using T = typename serde::detail::RemoveCvref<decltype(val)>::Out;
    const auto text = test::to_string_pretty(val).unwrap();
    check_ok(from_str<T>(text.as_str()), show(val).as_str());
}

/// `#[serde(untagged)]`
struct Value
{
    Option<collections::BTreeMap<String, String>> map{};
    i32 num = 0;

public:
    void serialize(auto& ser) const { map ? ser.serialize_any(*map) : ser.serialize_any(num); }

    template <typename D>
    static auto deserialize(D& des) -> D::template Result<Value>
    {
        auto content_res = des.deserialize_content();
        _TRY(content_res);
        const auto content = content_res.unwrap_unchecked();
        auto map = serde::from_content<collections::BTreeMap<String, String>, D>(content);
        if (map.is_ok())
        {
            return Value{Option<collections::BTreeMap<String, String>>{map.unwrap_unchecked()}};
        }
        auto num = serde::from_content<i32, D>(content);
        if (num.is_ok())
        {
            return Value{{}, num.unwrap_unchecked()};
        }
        return D::custom_error("data did not match any variant of untagged enum Value");
    }
};

struct WithValues
{
    collections::BTreeMap<String, Value> vals{};

public:
    IB_SERDE_FIELDS(WithValues, vals)
};

IB_TEST(always_works)
{
    auto a = WithValues{map(s("foo"), Value{{}, 0})};
    a.vals.insert(s("bar"), Value{Option<collections::BTreeMap<String, String>>{map(s("foo"), s("bar"))}});
    t(a);
}

struct Point
{
    f64 x = 0;
    f64 y = 0;
    String pt_type{};

public:
    IB_SERDE_FIELDS(Point, x, y, pt_type)
};

struct Component
{
    String base{};
    Tuple<f64, f64, f64, f64, f64, f64> transform{1.0, 0.0, 0.0, 1.0, 0.0, 0.0};

public:
    IB_SERDE_FIELDS(Component, base, transform)
};

struct Glyph
{
    Vec<Component> components{};
    Vec<Vec<Point>> contours{};

public:
    IB_SERDE_FIELDS(Glyph, components, contours)
};

IB_TEST(vec_of_vec_issue_387)
{
    t(Glyph{vec_of(Component{s("b")}, Component{s("c")}),
        vec_of(vec_of(Point{3.0, 4.0, s("line")}, Point{5.0, 6.0, s("line")}),
            vec_of(Point{0.0, 0.0, s("move")},
                Point{7.0, 9.0, s("offcurve")},
                Point{8.0, 10.0, s("offcurve")},
                Point{11.0, 12.0, s("curve")}))});
}

struct Inner
{
public:
    IB_SERDE_EMPTY(Inner)
};

struct Outer
{
    Vec<Inner> v1{};
    Vec<Inner> v2{};

public:
    IB_SERDE_FIELDS(Outer, v1, v2)
};

IB_TEST(vec_order_issue_356)
{
    t(Outer{vec_of(Inner{}), {}});
}

struct A
{
    String a{};
    String b{};

public:
    IB_SERDE_FIELDS(A, a, b)
};

struct B
{
    String a{};
    Vec<String> b{};

public:
    IB_SERDE_FIELDS(B, a, b)
};

struct C
{
    A a{};
    Vec<String> b{};
    Vec<B> c{};

public:
    IB_SERDE_FIELDS(C, a, b, c)
};

IB_TEST(values_before_tables_issue_403)
{
    t(C{A{s("aa"), s("ab")}, vec_of(s("b")), vec_of(B{s("cba"), vec_of(s("cbb"))})});
}

}  // namespace ib::IB_TOML_CRATE::test::ser_tables_last
