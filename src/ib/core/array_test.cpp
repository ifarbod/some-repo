// SPDX-FileCopyrightText: 2026 iFarbod
//
// SPDX-License-Identifier: LicenseRef-Proprietary

#include "ib/collections.hpp"
#include "ib/core/array.hpp"
#include "ib/serde/json.hpp"
#include "ib/test/test.hpp"

namespace ib::array::test
{

// MARK: layout

struct Wide
{
    u64 a;
    u8 b;
};

static_assert(sizeof(Array<u8, 3>) == 3);
static_assert(sizeof(Array<u32, 7>) == sizeof(u32) * 7);
static_assert(sizeof(Array<Wide, 5>) == sizeof(Wide) * 5);
static_assert(alignof(Array<Wide, 5>) == alignof(Wide));
static_assert(sizeof(Array<Array<u16, 3>, 2>) == 12);
static_assert(trait::tv_copy_<Array<i32, 4>>);
static_assert(!trait::tv_copy_<Array<String, 4>>);
static_assert(trait::tv_copy_<Array<i32, 0>>);
static_assert(trait::same_<decltype(Array{1, 2, 3}), Array<i32, 3>>);

template <typename T>
concept less_ = requires(const T& x) { x < x; };
static_assert(less_<Array<Str, 2>>);
static_assert(!less_<Array<String, 2>>, "a String has no order");

// MARK: constexpr

constexpr auto rotated(usize n) -> Array<i32, 5>
{
    auto res = Array{1, 2, 3, 4, 5};
    res.rotate_left(n);
    return res;
}

constexpr auto changed() -> Array<i32, 4>
{
    auto res = Array<i32, 4>::repeat(7);
    res[0] = 1;
    res.swap(0, 3);
    res.reverse();
    return res;
}

static_assert(Array{1, 2, 3}[1] == 2);
static_assert(Array<i32, 3>{}[2] == 0);
static_assert(Array<i32, 3>::len() == 3 && !Array<i32, 3>::is_empty() && Array<i32, 0>::is_empty());
static_assert(rotated(2) == Array{3, 4, 5, 1, 2});
static_assert(rotated(0) == Array{1, 2, 3, 4, 5});
static_assert(rotated(5) == Array{1, 2, 3, 4, 5});
static_assert(changed() == Array{1, 7, 7, 7});
static_assert(from_fn<4>([](usize i) { return i * i; }) == Array<usize, 4>{0, 1, 4, 9});
static_assert(Array{1, 2}.map([](i32 x) { return x * 2; }) == Array{2, 4});
static_assert(Array{1, 2, 3}.contains(3) && !Array{1, 2, 3}.contains(4));
static_assert(Array{1, 2} < Array{1, 3} && Array{2, 0} > Array{1, 9} && Array{1, 2} <= Array{1, 2});

/// counts how many of it are alive, and how often it was cloned
struct Counted
{
    inline static i32 s_alive = 0;
    inline static i32 s_clones = 0;
    i32 val;

public:
    explicit Counted(i32 x) : val{x} { s_alive += 1; }
    Counted(Counted&& other) : val{other.val} { s_alive += 1; }
    Counted& operator=(Counted&& other)
    {
        val = other.val;
        return *this;
    }
    ~Counted() { s_alive -= 1; }

    auto clone() const -> Counted
    {
        s_clones += 1;
        return Counted{val};
    }

    auto operator==(const Counted& other) const -> bool { return val == other.val; }
};

IB_TEST(access)
{
    auto a = Array{1, 2, 3};
    a[1] = 5;
    ib::assert_eq(a[1], 5);
    ib::assert_eq(*a.get(2), 3);
    ib::assert_(a.get(3).is_none(), "3 is out of range");
    ib::assert_(a.at(3).is_none(), "3 is out of range");
    *a.get_mut(0) = 9;
    *a.at(2) = 8;
    ib::assert_eq(a, Array{9, 5, 8});
    ib::assert_(a.get_mut(3).is_none(), "3 is out of range");

    *a.first_mut() = 1;
    *a.last_mut() = 3;
    ib::assert_eq(*a.first(), 1);
    ib::assert_eq(*a.last(), 3);

    static_assert(trait::same_<decltype(static_cast<const Array<i32, 3>&>(a).at(0)), Option<const i32&>>);
    static_assert(trait::same_<decltype(a.at(0)), Option<i32&>>);
}

IB_TEST(slices)
{
    auto a = Array{1, 2, 3, 4};
    ib::assert_eq(a[Range{1, 3}], a.as_slice()[Range{1, 3}]);
    ib::assert_eq(a[Range{1, $}].len(), 3U);
    a[Range{0, 2}].fill(0);
    ib::assert_eq(a, Array{0, 0, 3, 4});
    a.as_mut_slice()[3] = 7;
    ib::assert_eq(a[3], 7);

    const Slice<const i32> view = a;
    ib::assert_eq(view.len(), 4U);
    ib::assert_(a == view, "it is the same array");
    ib::assert_(a.starts_with(view[Range{0, 2}]), "it starts with it");
    ib::assert_(a.ends_with(view[Range{2, 4}]), "it ends with it");
    ib::assert_eq(a.chunks(3).count(), 2U);
    ib::assert_eq(a.windows(3).count(), 2U);
}

IB_TEST(each)
{
    auto a = Array{1, 2, 3};
    a.each_mut().for_each([](i32* p) { *p *= 2; });
    ib::assert_eq(a, Array{2, 4, 6});
    const auto refs = a.each_ref();
    static_assert(trait::same_<decltype(refs), const Array<const i32*, 3>>);
    ib::assert_eq(refs[2], &a[2]);
}

IB_TEST(split_first_last)
{
    auto a = Array{1, 2, 3};
    {
        const auto x = a.split_first().unwrap();
        ib::assert_eq(x.get<0>(), 1);
        ib::assert_eq(x.get<1>(), a[Range{1, 3}]);
        const auto y = a.split_last().unwrap();
        ib::assert_eq(y.get<0>(), 3);
        ib::assert_eq(y.get<1>(), a[Range{0, 2}]);
    }
    {
        auto x = a.split_first_mut().unwrap();
        x.get<0>() = 7;
        x.get<1>()[0] = 8;
        auto y = a.split_last_mut().unwrap();
        y.get<0>() = 9;
        ib::assert_eq(a, Array{7, 8, 9});
    }
}

IB_TEST(split_at)
{
    auto a = Array{1, 2, 3, 4, 5};
    ib::assert_eq(a.split_at(2).get<0>().len(), 2U);
    ib::assert_eq(a.split_at(2).get<1>().len(), 3U);
    auto parts = a.split_at_mut(4);
    parts.get<1>()[0] = 0;
    ib::assert_eq(a[4], 0);

    ib::assert_eq(a.split_array_ref<2>().get<0>(), Array{1, 2});
    ib::assert_eq(a.split_array_ref<2>().get<1>(), Array{3, 4, 0});
    ib::assert_eq(a.rsplit_array_ref<2>().get<0>(), Array{1, 2, 3});
    ib::assert_eq(a.rsplit_array_ref<2>().get<1>(), Array{4, 0});
    a.split_array_mut<1>().get<0>()[0] = 6;
    a.rsplit_array_mut<1>().get<1>()[0] = 7;
    ib::assert_eq(a, Array{6, 2, 3, 4, 7});
}

IB_TEST(as_chunks)
{
    auto a = Array{1, 2, 3, 4, 5};
    {
        const auto x = a.as_chunks<2>();
        ib::assert_eq(x.get<0>().len(), 2U);
        ib::assert_eq(x.get<0>()[1], Array{3, 4});
        ib::assert_eq(x.get<1>(), a[Range{4, 5}]);
        const auto y = a.as_rchunks<2>();
        ib::assert_eq(y.get<0>(), a[Range{0, 1}]);
        ib::assert_eq(y.get<1>()[0], Array{2, 3});
    }
    a.as_chunks_mut<2>().get<0>()[0].fill(0);
    a.as_rchunks_mut<2>().get<1>()[1].fill(9);
    ib::assert_eq(a, Array{0, 0, 3, 9, 9});
    ib::assert_eq(a.as_chunks<6>().get<0>().len(), 0U);
    ib::assert_eq(a.as_chunks<6>().get<1>().len(), 5U);
}

IB_TEST(change)
{
    auto a = Array{1, 2, 3, 4, 5};
    a.rotate_right(2);
    ib::assert_eq(a, Array{4, 5, 1, 2, 3});
    a.rotate_left(2);
    ib::assert_eq(a, Array{1, 2, 3, 4, 5});
    a.reverse();
    ib::assert_eq(a, Array{5, 4, 3, 2, 1});
    a.swap(0, 4);
    a.swap(1, 1);
    ib::assert_eq(a, Array{1, 4, 3, 2, 5});

    auto b = Array<i32, 5>::repeat(0);
    a.swap(b);
    ib::assert_eq(a, repeat<5>(0));
    i32 raw[] = {9, 8, 7, 6, 5};
    b.swap_with_slice(raw);
    ib::assert_eq(b, Array{9, 8, 7, 6, 5});
    ib::assert_eq(raw[1], 4);
    b.fill(3);
    ib::assert_eq(b, repeat<5>(3));
}

IB_TEST(iterate)
{
    auto a = Array{1, 2, 3};
    ib::assert_eq(a.iter().fold(0, [](i32 x, i32 y) { return x + y; }), 6);
    a.iter_mut().for_each([](i32& x) { x += 1; });
    auto sum = 0;
    for (const auto x : a)
    {
        sum += x;
    }
    for (auto& x : a)
    {
        x = 0;
    }
    ib::assert_eq(sum, 9);
    ib::assert_eq(a, Array{0, 0, 0});

    auto iter = Array{String::from("a"), String::from("b"), String::from("c")}.into_iter();
    ib::assert_eq(iter.len(), 3U);
    ib::assert_eq(iter.next_back().unwrap(), "c");
    ib::assert_eq(iter.next().unwrap(), "a");
    ib::assert_eq(iter.as_slice().len(), 1U);
    ib::assert_eq(mem::move(iter).collect<Vec<String>>().len(), 1U);
}

IB_TEST(map_and_zip)
{
    const auto a = Array{1, 2, 3};
    ib::assert_eq(a.map([](i32 x) { return string::format("<{}>", x); })[1], "<2>");

    auto names = Array{String::from("a"), String::from("b")};
    const auto moved = mem::move(names).map([](String s) { return s; });
    ib::assert_eq(moved[1], "b");

    const auto pairs = a.zip(Array{'x', 'y', 'z'});
    static_assert(trait::same_<decltype(pairs), const Array<Tuple<i32, char>, 3>>);
    ib::assert_eq(pairs[2].get<0>(), 3);
    ib::assert_eq(pairs[2].get<1>(), 'z');
    const auto owned = Array{String::from("a")}.zip(Array{String::from("b")});
    ib::assert_eq(owned[0].get<1>(), "b");
}

IB_TEST(try_map)
{
    const auto a = Array{1, 2, 3};
    auto calls = 0;
    const auto below = [&](i32 max)
    {
        return a.try_map(
            [&](i32 x) -> Option<i32>
            {
                calls += 1;
                return x < max ? Option{x * 2} : Option<i32>{};
            });
    };
    ib::assert_eq(*below(9), Array{2, 4, 6});
    calls = 0;
    ib::assert_(below(2).is_none(), "2 has no value");
    ib::assert_eq(calls, 2);

    const auto parse = [](i32 x) -> Result<String, i32>
    {
        if (x == 3)
        {
            return x;
        }
        return string::format("{}", x);
    };
    ib::assert_eq(a.try_map(parse).unwrap_err(), 3);
    ib::assert_eq(Array{4, 5}.try_map(parse).unwrap()[1], "5");
}

IB_TEST(construct)
{
    ib::assert_eq(try_from_fn<3>([](usize i) { return Option{i}; }).unwrap(), Array<usize, 3>{0, 1, 2});
    ib::assert_(try_from_fn<3>([](usize i) { return i < 2 ? Option{i} : Option<usize>{}; }).is_none(), "2 is none");

    const auto a = Array{1, 2, 3};
    using Two = Array<i32, 2>;
    using Three = Array<i32, 3>;
    ib::assert_eq(Three::try_from(a.as_slice()).unwrap(), a);
    ib::assert_(Two::try_from(a.as_slice()).is_none(), "the slice is longer");
    ib::assert_eq(Two::from_iter(a.iter()).unwrap(), Array{1, 2});
    ib::assert_((Array<i32, 4>::from_iter(a.iter()).is_none()), "the slice is shorter");

    auto x = 5;
    from_mut(x)[0] = 6;
    ib::assert_eq(from_ref(x)[0], 6);
    ib::assert_eq(&from_ref(x)[0], &x);
}

IB_TEST(empty)
{
    auto a = Array<String, 0>{};
    ib::assert_eq(a.len(), 0U);
    ib::assert_(a.is_empty() && a.as_slice().is_empty(), "it has no elements");
    ib::assert_(a.first().is_none() && a.last().is_none() && a.get(0).is_none(), "it has no elements");
    ib::assert_(a.split_first().is_none() && a.split_last_mut().is_none(), "it has no elements");
    ib::assert_(a.iter().next().is_none(), "it has no elements");
    a.reverse();
    a.rotate_left(0);
    a.fill(String::from("x"));
    a.for_each([](const String&) { ib::assert_(false, "it has no elements"); });
    ib::assert_eq(a.map([](const String&) { return 1; }).len(), 0U);
    ib::assert_eq(a.clone(), a);
    ib::assert_((Array<i32, 0>{} <=> Array<i32, 0>{}) == 0, "they are equal");
    ib::assert_eq(string::format("{}", a), "[]");
    ib::assert_((Array<i32, 0>::from_iter(Array{1}.iter()).is_some()), "there is nothing to take");
}

IB_TEST(ownership)
{
    Counted::s_alive = 0;
    Counted::s_clones = 0;
    {
        auto a = Array<Counted, 3>::from_fn([](usize i) { return Counted{i32(i)}; });
        ib::assert_eq(Counted::s_alive, 3);
        const auto b = a.clone();
        ib::assert_eq(Counted::s_alive, 6);
        ib::assert_eq(Counted::s_clones, 3);
        ib::assert_(a == b, "it is a clone");
        a.fill(Counted{7});
        ib::assert_eq(Counted::s_clones, 6);
        ib::assert_eq(a[2].val, 7);

        // the elements that were made before the first none are dropped
        const auto res = b.try_map([](const Counted& x) { return x.val < 2 ? Option{x.clone()} : Option<Counted>{}; });
        ib::assert_(res.is_none(), "the last one is 2");
        ib::assert_eq(Counted::s_alive, 6);

        auto iter = mem::move(a).into_iter();
        ib::assert_eq(iter.next().unwrap().val, 7);
    }
    ib::assert_eq(Counted::s_alive, 0);
}

IB_TEST(compare)
{
    ib::assert_ne(Array{1, 2}, Array{1, 3});
    ib::assert_lt(Array{1, 2}, Array{1, 3});
    ib::assert_ge(Array{2, 0}, Array{1, 9});
    ib::assert_lt(Array{Str{"a"}, Str{"b"}}, Array{Str{"a"}, Str{"c"}});
    ib::assert_lt(Array{Array{1, 2}, Array{3, 4}}, Array{Array{1, 2}, Array{3, 5}});

    const auto nan = Array{1.0, __builtin_nan("")};
    ib::assert_(!(nan == nan) && !(nan < nan) && !(nan >= nan), "NaN has no order");
    ib::assert_lt(nan, Array{2.0, 0.0});
}

IB_TEST(hash)
{
    const auto hash_of = [](const auto& x)
    {
        auto state = DefaultHasher{};
        state.write_any(x);
        return state.finish();
    };
    ib::assert_eq(hash_of(Array{1, 2, 3}), hash_of(Array{1, 2, 3}));
    ib::assert_ne(hash_of(Array{1, 2, 3}), hash_of(Array{1, 3, 2}));
    ib::assert_ne(hash_of(Array<i32, 0>{}), hash_of(Array{0}));

    auto map = collections::HashMap<Array<i32, 2>, i32>{};
    map.insert(Array{1, 2}, 3);
    ib::assert_eq(*map.get(Array{1, 2}), 3);
}

IB_TEST(fmt)
{
    ib::assert_eq(string::format("{}", Array{1, 2, 3}), "[1, 2, 3]");
    ib::assert_eq(string::format("{}", Array{Array{1}, Array{2}}), "[[1], [2]]");
}

struct WithArrays
{
    i32 raw[2] = {};
    Array<String, 2> names{};

public:
    void serialize(auto& ser) const
    {
        auto obj = ser.serialize_obj();
        obj.serialize_entry("raw", raw);
        obj.serialize_entry("names", names);
    }

    template <typename D>
    static auto deserialize(D& des) -> D::template Result<WithArrays>
    {
        auto res = WithArrays{};
        _TRY(serde::deserialize_struct(
            des, {"WithArrays"}, serde::field("raw", res.raw), serde::field("names", res.names)));
        return res;
    }
};

template <typename T>
static auto read(Str text) -> serde::json::Result<T>
{
    return serde::json::Deserializer::from_str(text).template deserialize_any<T>();
}

IB_TEST(serde)
{
    using serde::json::to_string;

    ib::assert_eq(to_string(Array{1, 2, 3}), "[1, 2, 3]");
    ib::assert_eq((read<Array<i32, 3>>("[1, 2, 3]").unwrap()), Array{1, 2, 3});
    ib::assert_eq((read<Array<Array<i32, 2>, 2>>("[[1,2],[3,4]]").unwrap()), Array{Array{1, 2}, Array{3, 4}});
    ib::assert_((read<Array<i32, 3>>("[1, 2]").is_err()), "an element is missing");
    ib::assert_((read<Array<i32, 1>>("[1, 2]").is_err()), "there is one more");
    ib::assert_((read<Array<i32, 0>>("[]").is_ok()), "it is empty");

    const auto text = Str{R"({"raw": [4, 5], "names": ["a", "b"]})"};
    const auto val = read<WithArrays>(text).unwrap();
    ib::assert_eq(val.raw[1], 5);
    ib::assert_eq(val.names[1], "b");
    ib::assert_eq(to_string(val), text);
}

}  // namespace ib::array::test
