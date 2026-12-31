// SPDX-FileCopyrightText: 2026 iFarbod
//
// SPDX-License-Identifier: LicenseRef-Proprietary

#include "ib/collections.hpp"
#include "ib/core/array.hpp"
#include "ib/core/tuple.hpp"
#include "ib/serde/json.hpp"
#include "ib/test/test.hpp"

namespace ib::tuple::test
{

// MARK: layout

struct Empty
{
};

struct Empty2
{
};

static_assert(sizeof(Tuple<Empty, i32>) == sizeof(i32));
static_assert(sizeof(Tuple<i32, Empty>) == sizeof(i32));
static_assert(sizeof(Tuple<Empty, Empty2, i64>) == sizeof(i64));
static_assert(sizeof(Tuple<i32, i32>) == 8);
static_assert(sizeof(Tuple<u8, u32, u8>) == 12);
static_assert(sizeof(Tuple<i32&, i64&>) == 2 * sizeof(void*));
static_assert(__is_empty(Tuple<>));

// a tuple is trivially copyable if its elements are, which Option and Vec depend on
static_assert(trait::tv_copy_<Tuple<i32, f64>>);
static_assert(trait::tv_copy_<Tuple<>>);
static_assert(trait::tv_copy_<Tuple<const i32&, const String&>>);
static_assert(!trait::tv_copy_<Tuple<i32, String>>);

// MARK: types

using Mixed = Tuple<i32, const f64, String&, Str&&>;
static_assert(tuple_size_v<Mixed> == 4 && tuple_size_v<const Mixed&> == 4 && tuple_size<Tuple<>>::value == 0);
static_assert(Mixed::size() == 4);
static_assert(trait::same_<tuple_element_t<0, Mixed>, i32>);
static_assert(trait::same_<tuple_element_t<0, const Mixed>, const i32>);
static_assert(trait::same_<tuple_element_t<0, Mixed&>, i32&>);
static_assert(trait::same_<tuple_element_t<0, const Mixed&>, const i32&>);
static_assert(trait::same_<tuple_element_t<0, Mixed&&>, i32&&>);
static_assert(trait::same_<tuple_element_t<1, Mixed>, const f64>);
static_assert(trait::same_<tuple_element_t<2, Mixed>, String&>);
static_assert(trait::same_<tuple_element_t<3, Mixed>, Str&&>);

template <typename T, usize I>
using Got = decltype(get<I>(ops::declval<T>()));

using Value = Tuple<i32>;
static_assert(trait::same_<Got<Value&, 0>, i32&>);
static_assert(trait::same_<Got<const Value&, 0>, const i32&>);
static_assert(trait::same_<Got<Value&&, 0>, i32&&>);
static_assert(trait::same_<Got<const Value&&, 0>, const i32&&>);
using Lref = Tuple<i32&>;
static_assert(trait::same_<Got<Lref&, 0>, i32&>);
static_assert(trait::same_<Got<const Lref&, 0>, i32&>);
static_assert(trait::same_<Got<Lref&&, 0>, i32&>);
using Rref = Tuple<i32&&>;
static_assert(trait::same_<Got<Rref&, 0>, i32&>);
static_assert(trait::same_<Got<Rref&&, 0>, i32&&>);

// `get<X>` does not compile for the ones that are not 1
static_assert(tuple_count_v<i32, Tuple<i32, f64>> == 1);
static_assert(tuple_count_v<i32, Tuple<i32, i32>> == 2);
static_assert(tuple_count_v<u8, Tuple<i32, i32>> == 0);

template <typename T, usize I>
concept has_ = requires(T& t) { t.template get<I>(); };
static_assert(has_<Tuple<i32, i32>, 1>);
static_assert(!has_<Tuple<i32, i32>, 2>);
static_assert(!has_<Tuple<>, 0>);

struct OnlyExplicit
{
    i32 val;
    constexpr explicit OnlyExplicit(i32 x) : val{x} {}
};
static_assert(trait::into_<Tuple<i32, f32>, Tuple<i64, f64>>);
static_assert(!trait::into_<Tuple<i32>, Tuple<OnlyExplicit>>);
static_assert(__is_constructible(Tuple<OnlyExplicit>, Tuple<i32>));
static_assert(__is_constructible(Tuple<OnlyExplicit>, i32));
static_assert(!__is_constructible(Tuple<i32, i32>, Tuple<i32>));
static_assert(!__is_constructible(Tuple<OnlyExplicit>));

// MARK: constexpr

constexpr auto swapped() -> Tuple<i32, char>
{
    auto a = Tuple{1, 'a'};
    auto b = Tuple{2, 'b'};
    a.swap(b);
    get<0>(a) += 10;
    return a;
}

constexpr auto tied() -> i32
{
    auto a = 0;
    auto b = 0;
    tie(a, ignore, b) = Tuple{1, 2, 3};
    return a * 10 + b;
}

static_assert(get<1>(Tuple{1, 2}) == 2);
static_assert(get<char>(Tuple{1, 'x'}) == 'x');
static_assert(swapped() == Tuple{12, 'b'});
static_assert(tied() == 13);
static_assert(tuple_cat(Tuple{1}, Tuple<>{}, Tuple{'a', 2.0}) == Tuple{1, 'a', 2.0});
static_assert(apply([](i32 a, i32 b) { return a - b; }, Tuple{5, 3}) == 2);
static_assert(Tuple{1, 'a'} < Tuple{1, 'b'} && Tuple{2, 'a'} > Tuple{1, 'b'} && Tuple<>{} == Tuple<>{});
static_assert(Tuple<i32, i32>{} == Tuple{0, 0});
static_assert(trait::same_<decltype(tuple_cat(Tuple<i32&>{ops::declval<i32&>()}, Tuple<u8>{})), Tuple<i32&, u8>>);

struct OnlyMove
{
    i32 val = 0;

public:
    explicit OnlyMove(i32 x) : val{x} {}
    OnlyMove(OnlyMove&& other) : val{mem::take(other.val)} {}
    OnlyMove& operator=(OnlyMove&& other)
    {
        val = mem::take(other.val);
        return *this;
    }
};

IB_TEST(access)
{
    auto t = Tuple{1, 2.0, Str{"abc"}};
    ib::assert_eq(get<0>(t), 1);
    ib::assert_eq(t.get<1>(), 2.0);
    ib::assert_eq(get<Str>(t), Str{"abc"});
    get<0>(t) = 5;
    t.get<f64>() = 6.0;
    ib::assert_eq(t, Tuple{5, 6.0, Str{"abc"}});
}

template <typename T>
concept has_size = requires { tuple_size<T>::value; };

static_assert(has_size<const Tuple<i32>&>);
static_assert(!has_size<i32> && !has_size<const i32> && !has_size<const i32&>);

IB_TEST(more_than_16)
{
    const auto t = Tuple{0, 1, 2, 3, 4, 5, 6, 7, 8, 9, 10, 11, 12, 13, 14, 15, 16, 17};
    ib::assert_eq(get<17>(t), 17);
    auto sum = 0;
    t.for_each([&](i32 x) { sum += x; });
    ib::assert_eq(sum, 153);
}

IB_TEST(construct)
{
    // `{}`, and a type that converts
    const Tuple<Str, i64> a = {{}, 3};
    ib::assert_eq(a, Tuple<Str, i64>{"", 3});
    const Tuple<i64, f64> b = Tuple<i32, f32>{1, 0.5F};
    ib::assert_eq(b, Tuple<i64, f64>{1, 0.5});
    ib::assert_eq(get<0>(Tuple<OnlyExplicit, i32>{Tuple{7, 8}}).val, 7);
    ib::assert_eq(get<0>(Tuple<OnlyExplicit>{9}).val, 9);

    auto c = Tuple<i64, Str>{};
    c = Tuple<i32, cstr_t>{4, "x"};
    ib::assert_eq(c, Tuple<i64, Str>{4, "x"});

    // a tuple in a tuple
    const auto nested = Tuple<Tuple<i32>>{Tuple{1}};
    ib::assert_eq(get<0>(get<0>(nested)), 1);
}

IB_TEST(only_move)
{
    auto a = Tuple{OnlyMove{1}, OnlyMove{2}};
    auto b = mem::move(a);
    ib::assert_eq(get<0>(a).val, 0);
    ib::assert_eq(get<1>(b).val, 2);
    a = mem::move(b);
    ib::assert_eq(get<0>(a).val, 1);
    const auto taken = get<1>(mem::move(a));
    ib::assert_eq(taken.val, 2);
    static_assert(!__is_constructible(Tuple<OnlyMove>, const Tuple<OnlyMove>&));

    auto all = tuple_cat(Tuple{OnlyMove{3}}, Tuple{4, OnlyMove{5}});
    static_assert(trait::same_<decltype(all), Tuple<OnlyMove, i32, OnlyMove>>);
    ib::assert_eq(get<2>(all).val, 5);
}

IB_TEST(references)
{
    auto a = 1;
    auto b = 2;
    auto x = 3;
    auto y = 4;
    auto refs = Tuple<i32&, i32&>{a, b};
    refs = Tuple<i32&, i32&>{x, y};
    ib::assert_eq(Tuple{a, b}, Tuple{3, 4});
    refs = Tuple{5, 6};
    ib::assert_eq(Tuple{a, b}, Tuple{5, 6});
    ib::assert_eq(Tuple{x, y}, Tuple{3, 4});

    // swaps two variables
    tie(x, y) = Tuple{y, x};
    ib::assert_eq(Tuple{x, y}, Tuple{4, 3});
}

IB_TEST(references_in_option)
{
    // an Option that is assigned refers to something else, and the values stay as they are
    auto a = 1;
    auto b = 2;
    auto opt = Option<Tuple<i32&, i32&>>{Tuple<i32&, i32&>{a, a}};
    opt = Option<Tuple<i32&, i32&>>{Tuple<i32&, i32&>{b, b}};
    ib::assert_eq(Tuple{a, b}, Tuple{1, 2});
    ib::assert_eq(&get<0>(*opt), &b);
}

IB_TEST(tuple_tie)
{
    auto a = 1;
    auto b = 2.0;
    auto c = Str{"abc"};
    auto t = tie(a, b, c);
    static_assert(trait::same_<decltype(t), Tuple<i32&, f64&, Str&>>);
    ib::assert_eq(get<0>(t), 1);
    t = Tuple{7, 8.0, Str{"x"}};
    ib::assert_eq(a, 7);
    ib::assert_eq(c, "x");
}

IB_TEST(make)
{
    const auto a = 1;
    const auto t = make_tuple(a, "abc", String::from("d"));
    static_assert(trait::same_<decltype(t), const Tuple<i32, const char*, String>>);
    ib::assert_eq(get<2>(t), "d");

    auto text = String::from("moved");
    const auto pass = [](auto&&... x)
    {
        return forward_as_tuple(static_cast<decltype(x)&&>(x)...)
            .apply([](const auto& s, String o) { return string::format("{} {}", s, o); });
    };
    ib::assert_eq(pass(a, mem::move(text)), "1 moved");
    static_assert(trait::same_<decltype(forward_as_tuple(a, 2)), Tuple<const i32&, i32&&>>);
}

struct Point
{
    i32 x;
    String name;

public:
    Point(i32 a, String b) : x{a}, name{mem::move(b)} {}
};

IB_TEST(apply_and_make_from)
{
    auto t = Tuple{1, String::from("p")};
    apply([](i32& x, String&) { x = 2; }, t);
    ib::assert_eq(apply([](i32 x, const String& s) { return string::format("{}{}", x, s); }, t), "2p");

    const auto p = make_from_tuple<Point>(mem::move(t));
    ib::assert_eq(p.x, 2);
    ib::assert_eq(p.name, "p");
}

IB_TEST(cat)
{
    const auto a = Tuple{1, String::from("a")};
    static_assert(trait::same_<decltype(tuple_cat()), Tuple<>>);
    auto num = 5;
    auto t = tuple_cat(Tuple{String::from("b")}, tie(num), Tuple<>{}, Tuple{'c'});
    static_assert(trait::same_<decltype(t), Tuple<String, i32&, char>>);
    get<1>(t) = 6;
    ib::assert_eq(num, 6);
    ib::assert_eq(get<0>(t), "b");
    ib::assert_eq(get<0>(tuple_cat(Tuple{get<0>(a)})), 1);
}

IB_TEST(for_each)
{
    auto t = Tuple{String::from("a"), String::from("b")};
    t.for_each([](String& s) { s.push('!'); });
    auto res = Vec<String>{};
    static_cast<const Tuple<String, String>&>(t).for_each([&](const String& s) { res.push(s.clone()); });
    mem::move(t).for_each([&](String&& s) { res.push(mem::move(s)); });
    ib::assert_eq(res.len(), 4U);
    ib::assert_eq(res[1], "b!");
    ib::assert_(get<0>(t).is_empty(), "it was moved");
}

IB_TEST(tuple_struct)
{
    const auto t = Tuple{1, 2.0};
    auto [a, b] = t;
    ib::assert_eq(a, 1);
    ib::assert_eq(b, 2.0);
}

IB_TEST(bindings)
{
    // a copy, or the elements themselves
    auto t = Tuple{1, String::from("a"), Empty{}};
    {
        auto& [x, name, empty] = t;
        x = 5;
        name.push_str("b");
        static_assert(trait::same_<decltype(x), i32> && trait::same_<decltype(empty), Empty>);
    }
    ib::assert_eq(get<0>(t), 5);
    ib::assert_eq(get<1>(t), "ab");
    {
        const auto& [x, name, empty] = t;
        ib::assert_eq(&name, &get<1>(t));
        static_assert(trait::same_<decltype(x), const i32> && trait::same_<decltype(empty), const Empty>);
    }

    // what can only be moved
    auto [ptr, n] = Tuple{Box<i32>::new_(3), 4};
    ib::assert_eq(*ptr + n, 7);

    // a reference stays one, also if the tuple is const
    auto target = 1;
    const auto [ref, val] = Tuple<i32&, i32>{target, 2};
    ref = val;
    ib::assert_eq(target, 2);

    auto sum = 0;
    for (const auto& [x, y] : Array{Tuple{1, 2}, Tuple{3, 4}})
    {
        sum += x * y;
    }
    ib::assert_eq(sum, 14);
}

IB_TEST(compare)
{
    ib::assert_ne(Tuple{1, 2}, Tuple{1, 3});
    ib::assert_lt(Tuple{1, Str{"a"}}, Tuple{1, Str{"b"}});
    ib::assert_ge(Tuple{2, 0}, Tuple{1, 9});
    ib::assert_eq(Tuple<i32, i64>{1, 2}, Tuple<i64, i32>{1, 2});
    ib::assert_lt(Tuple{Tuple{1, 2}, 3}, Tuple{Tuple{1, 3}, 0});
    const auto nan = Tuple{1, __builtin_nan("")};
    ib::assert_(!(nan == nan) && !(nan < nan) && !(nan > nan) && !(nan <= nan), "NaN has no order");

    // the comparison stops at the first element that is different
    ib::assert_lt(nan, Tuple{2, 0.0});
}

IB_TEST(clone)
{
    auto x = 1;
    const auto a = Tuple<String, i32&>{String::from("a"), x};
    const auto b = a.clone();
    ib::assert_eq(get<0>(b), "a");
    ib::assert_eq(&get<1>(b), &x);

    // the elements are cloned with the Vec
    auto v = Vec<Tuple<String, i32>>{};
    v.push(Tuple{String::from("b"), 2});
    const auto w = v.clone();
    ib::assert_ne(get<0>(w[0]).as_str().as_ptr(), get<0>(v[0]).as_str().as_ptr());
}

IB_TEST(hash)
{
    const auto hash_of = [](const auto& x)
    {
        auto state = DefaultHasher{};
        state.write_any(x);
        return state.finish();
    };
    ib::assert_eq(hash_of(Tuple{1, Str{"a"}}), hash_of(Tuple{1, Str{"a"}}));
    ib::assert_ne(hash_of(Tuple{1, 2}), hash_of(Tuple{2, 1}));

    auto map = collections::HashMap<Tuple<i32, Str>, i32>{};
    map.insert(Tuple{1, Str{"a"}}, 5);
    ib::assert_eq(*map.get(Tuple{1, Str{"a"}}), 5);
}

IB_TEST(extend)
{
    auto unzipped = Tuple<Vec<i32>, Vec<char>>{};
    unzipped.extend(Array{Tuple{1, 'a'}, Tuple{2, 'b'}}.into_iter());
    ib::assert_eq(get<0>(unzipped)[1], 2);
    ib::assert_eq(get<1>(unzipped)[0], 'a');
}

IB_TEST(array)
{
    ib::assert_eq(array::from_tuple(Tuple{1, 2, 3}), Array{1, 2, 3});
}

IB_TEST(tuple_fmt)
{
    ib::assert_eq(string::format("{}", Tuple{1, 2, 3}), "(1, 2, 3)");
    ib::assert_eq(string::format("{}", Tuple{1}), "(1)");
    ib::assert_eq(string::format("{}", Tuple<>{}), "()");
}

IB_TEST(serde)
{
    using T = Tuple<i32, String, Tuple<bool, i32>>;
    const auto text = Str{R"([1, "a", [true, 2]])"};
    const auto val = serde::json::Deserializer::from_str(text).deserialize_any<T>().unwrap();
    ib::assert_eq(get<1>(val), "a");
    ib::assert_eq(get<2>(val), Tuple{true, 2});
    ib::assert_eq(serde::json::to_string(val), text);
    ib::assert_(serde::json::Deserializer::from_str("[1]").deserialize_any<T>().is_err(), "two are missing");
}

}  // namespace ib::tuple::test
