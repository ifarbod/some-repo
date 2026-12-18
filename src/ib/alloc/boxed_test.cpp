// SPDX-FileCopyrightText: 2026 iFarbod
//
// SPDX-License-Identifier: LicenseRef-Proprietary

#include "ib/test/test.hpp"

namespace ib::boxed::test
{

IB_TEST(obj)
{
    auto b1 = box(42);
    ib::assert_eq(*b1, 42);

    auto b2 = box(43);
    ib::assert_eq(*b2, 43);

    mem::swap(b1, b2);
    ib::assert_eq(*b1, 43);
    ib::assert_eq(*b2, 42);
}

IB_TEST(fun)
{
    auto f1 = [](i32 x) { return 10 * x; };

    auto b1 = Box<i32(i32)>::new_(f1);
    ib::assert_eq(b1(1), 10);

    auto b2 = mem::move(b1);
    ib::assert_eq(b2(2), 20);
}

// an object with a call operator that is not const, and that is not a lambda
struct Accumulate
{
    i32 total = 0;

    void operator()(i32& into, const i32& add)
    {
        total += add;
        into = total;
    }
};

// what is moved into a call arrives as what it was
struct MoveOnly
{
    i32 value;

    explicit MoveOnly(i32 v) : value{v} {}
    MoveOnly(MoveOnly&& other) : value{mem::replace(other.value, -1)} {}
    MoveOnly(const MoveOnly&) = IB_DECL_DELETE("the test is of a value that can only be moved");
};

static auto plus_one(const i32& v) -> i32
{
    return v + 1;
}

IB_TEST(fun_of_references)
{
    // a reference that the function writes through
    auto set = Box<void(i32&)>::new_([](i32& out) { out = 7; });
    auto x = 0;
    set(x);
    ib::assert_eq(x, 7);

    // a mutable and a const reference, and a state that the call changes
    auto acc = Box<void(i32&, const i32&)>::new_(Accumulate{});
    auto sum = 0;
    acc(sum, 5);
    acc(sum, 6);
    ib::assert_eq(sum, 11);

    // an rvalue reference, and a value that can only be moved
    auto take = Box<i32(MoveOnly&&)>::new_([](MoveOnly&& from) { return MoveOnly{mem::move(from)}.value; });
    auto m = MoveOnly{9};
    ib::assert_eq(take(mem::move(m)), 9);
    ib::assert_eq(m.value, -1);

    auto by_value = Box<i32(MoveOnly)>::new_([](MoveOnly owned) { return owned.value; });
    ib::assert_eq(by_value(MoveOnly{4}), 4);

    // a plain function
    auto fun = Box<i32(const i32&)>::new_(&plus_one);
    ib::assert_eq(fun(1), 2);
}

}  // namespace ib::boxed::test
