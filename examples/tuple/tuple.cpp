// SPDX-FileCopyrightText: 2026 iFarbod
//
// SPDX-License-Identifier: LicenseRef-Proprietary

// What a Tuple can do. A check that fails ends the program with an error.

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
    auto t = Tuple{1, 2.5, Str{"three"}};
    io::println("a tuple: {}", t);

    // by position, or by type if there is only one of it
    ib::assert_eq(t.get<0>(), 1);
    ib::assert_eq(tuple::get<2>(t), "three");
    ib::assert_eq(tuple::get<f64>(t), 2.5);
    t.get<0>() = 10;
    ib::assert_eq(t, Tuple{10, 2.5, Str{"three"}});
}

struct Rect
{
    i32 width;
    i32 height;

public:
    Rect(i32 w, i32 h) : width{w}, height{h} {}
};

static void unpack()
{
    // the elements are the arguments of a function
    const auto area = tuple::apply([](i32 w, i32 h) { return w * h; }, Tuple{3, 4});
    const auto rect = tuple::make_from_tuple<Rect>(Tuple{3, 4});
    io::println("the area of {}x{}: {}", rect.width, rect.height, area);
    ib::assert_eq(area, rect.width * rect.height);

    // or variables
    const auto [width, height] = Tuple{3, 4};
    ib::assert_eq(width * height, area);

    // variables that are there already
    auto a = 1;
    auto b = 2;
    tie(a, b) = Tuple{b, a};
    io::println("swapped: {} {}", a, b);
    ib::assert_eq(Tuple{a, b}, Tuple{2, 1});
}

static void join()
{
    const auto all = tuple::tuple_cat(Tuple{1, 'b'}, Tuple<>{}, Tuple{Str{"c"}});
    io::println("joined: {}", all);
    ib::assert_eq(all, Tuple{1, 'b', Str{"c"}});
}

static void compare()
{
    // the first element that is different decides
    ib::assert_lt(Tuple{1, 9}, Tuple{2, 0});
    ib::assert_eq(Tuple{1, 2} == Tuple{1, 2}, true);

    // a tuple is the key of a map if its elements can be one
    auto cities = collections::HashMap<Tuple<i32, i32>, Str>{};
    cities.insert(Tuple{52, 13}, "Berlin");
    cities.insert(Tuple{48, 2}, "Paris");
    io::println("at {}: {}", Tuple{48, 2}, *cities.get(Tuple{48, 2}));
    ib::assert_eq(*cities.get(Tuple{48, 2}), "Paris");
}

static void own()
{
    // a reference refers to the variable, also after an assignment
    auto count = 1;
    auto refs = Tuple<i32&, Str>{count, "count"};
    refs.get<0>() += 1;
    ib::assert_eq(count, 2);

    // a Box can only be moved, and so can the tuple
    auto owner = Tuple{Box<i32>::new_(5), String::from("five")};
    auto moved = mem::move(owner);
    const auto boxed = mem::move(moved).get<0>();
    io::println("moved out: {}", *boxed);
    ib::assert_eq(*boxed, 5);
}

static void serialize()
{
    // a tuple is an array with a fixed length
    using Entry = Tuple<String, i32, Option<bool>>;
    const auto text = Str{R"([["a", 1, true], ["b", 2, null]])"};
    const auto entries = serde::json::Deserializer::from_str(text).deserialize_any<Vec<Entry>>().unwrap();
    io::println("from JSON: {} is {}", entries[1].get<0>(), entries[1].get<1>());
    ib::assert_eq(entries.len(), 2U);
    ib::assert_eq(serde::json::to_string(entries), text);
}

}  // namespace example

int main()
{
    example::access();
    example::unpack();
    example::join();
    example::compare();
    example::own();
    example::serialize();
    return 0;
}
