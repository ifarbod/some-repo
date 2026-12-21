// SPDX-FileCopyrightText: 2026 iFarbod
//
// SPDX-License-Identifier: LicenseRef-Proprietary

#pragma once

#include "ib/alloc.hpp"

namespace ib::test
{

using Loc = panic::SourceLoc;

struct TestFn
{
    using Fun = void (*)();
    Str m_mod;
    Str m_name;
    Loc m_loc;
    Fun m_func;

public:
    auto run() const -> bool;
};

struct IB_GSL_POINTER TestMod
{
    Str m_name;
    Vec<TestFn> m_tests;

public:
    explicit TestMod(Str name IB_LIFETIMEBOUND);
    ~TestMod();
    TestMod(TestMod&&);
    TestMod& operator=(TestMod&&);

    auto name() const -> Str;
    auto count() const -> usize;
    auto tests() const -> Slice<const TestFn>;
    void regist(const TestFn& test);
};

auto mods() -> Slice<const TestMod>;
auto regist_test(Str type, Loc loc, void (*fun)()) -> bool;

template <typename T>
auto regist(SourceLoc loc = SourceLoc::current()) -> bool
{
    const auto func = &T::test;
    const auto type = reflect::type_name<T>();
    return test::regist_test(type, loc, func);
}

}  // namespace ib::test

#if defined(__INTELLISENSE__) || defined(__clang_analyzer__)
#define IB_TEST(X) void _##X()
#else
#define IB_TEST(X)                                    \
    struct _##X                                       \
    {                                                 \
        static const bool _UT_;                       \
        static void test();                           \
    };                                                \
    const bool _##X::_UT_ = ib::test::regist<_##X>(); \
    void _##X::test()
#endif
