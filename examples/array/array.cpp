// SPDX-FileCopyrightText: 2026 iFarbod
//
// SPDX-License-Identifier: LicenseRef-Proprietary

// What an Array can do. A check that fails ends the program with an error.

#include "ib/alloc.hpp"
#include "ib/collections.hpp"
#include "ib/io.hpp"
#include "ib/serde/json.hpp"
#include "ib/test.hpp"

using namespace ib;

namespace example
{

static void access()
{
    auto a = Array{10, 20, 30, 40};
    io::println("an array of {}: {}", a.len(), a);

    a[0] = 11;
    ib::assert_eq(a[0], 11);
    ib::assert_(a.get(4).is_none(), "there is no fifth element");

    // a part of it is a Slice, nothing is copied
    const auto middle = a[{1, 3}];
    ib::assert_eq(middle.len(), 2U);
    ib::assert_eq(middle[0], 20);

    auto sum = 0;
    for (const auto x : a)
    {
        sum += x;
    }
    ib::assert_eq(sum, 101);
    ib::assert_eq(a.iter().fold(0, [](i32 x, i32 y) { return x + y; }), sum);
}

static void create()
{
    const auto squares = array::from_fn<5>([](usize i) { return i32(i * i); });
    const auto names = squares.map([](i32 x) { return string::format("#{}", x); });
    const auto pairs = squares.zip(Array{'a', 'b', 'c', 'd', 'e'});
    io::println("squares: {}\nnames: {}\npairs: {}", squares, names, pairs);
    ib::assert_eq(squares, Array{0, 1, 4, 9, 16});
    ib::assert_eq(names[2], "#4");
    ib::assert_eq(pairs[4], Tuple{16, 'e'});
    ib::assert_eq(array::repeat<3>(7), Array{7, 7, 7});
}

static void split()
{
    const auto a = Array{1, 2, 3, 4, 5};
    const auto first = a.split_first().unwrap();
    const auto last = a.split_last().unwrap();
    io::println("the first is {}, the last is {}", first.get<0>(), last.get<0>());
    ib::assert_eq(first.get<1>(), a[{1, 5}]);
    ib::assert_eq(last.get<1>(), a[{0, 4}]);

    // the length of the parts is a part of their type
    const auto chunks = a.as_chunks<2>();
    ib::assert_eq(chunks.get<0>()[1], Array{3, 4});
    ib::assert_eq(chunks.get<1>().len(), 1U);

    auto count = 0;
    a.chunks(2).for_each([&](Slice<const i32>) { count += 1; });
    ib::assert_eq(count, 3);
}

static void change()
{
    auto a = Array{1, 2, 3, 4, 5};
    a.rotate_left(2);
    ib::assert_eq(a, Array{3, 4, 5, 1, 2});
    a.reverse();
    ib::assert_eq(a, Array{2, 1, 5, 4, 3});
    a.swap(0, 1);
    ib::assert_eq(a, Array{1, 2, 5, 4, 3});
    io::println("rotated, reversed and swapped: {}", a);
    a.fill(0);
    ib::assert_eq(a, array::repeat<5>(0));
}

static void compare()
{
    ib::assert_lt(Array{1, 2, 3}, Array{1, 3, 0});

    auto moves = collections::HashMap<Array<i32, 2>, Str>{};
    moves.insert(Array{0, 1}, "up");
    moves.insert(Array{1, 0}, "right");
    io::println("{} is {}", Array{0, 1}, *moves.get(Array{0, 1}));
    ib::assert_eq(*moves.get(Array{0, 1}), "up");
}

static void serialize()
{
    using Matrix = Array<Array<i32, 2>, 2>;
    const auto text = Str{"[[1, 2], [3, 4]]"};
    const auto matrix = serde::json::Deserializer::from_str(text).deserialize_any<Matrix>().unwrap();
    io::println("from JSON: {}", matrix);
    ib::assert_eq(matrix[1][0], 3);
    ib::assert_eq(serde::json::to_string(matrix), text);

    // the length has to be right
    ib::assert_(serde::json::Deserializer::from_str("[[1, 2]]").deserialize_any<Matrix>().is_err(), "a row is missing");
}

}  // namespace example

int main()
{
    example::access();
    example::create();
    example::split();
    example::change();
    example::compare();
    example::serialize();
    return 0;
}
