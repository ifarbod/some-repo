// SPDX-FileCopyrightText: 2026 iFarbod
//
// SPDX-License-Identifier: LicenseRef-Proprietary

#include "ib/core/trait.hpp"
#include "ib/test.hpp"

namespace ib::trait::test
{

struct A
{
    A() = default;
    ~A() = default;

    A(const A&) = default;
    A(A&&) = default;

    A& operator=(const A&) = default;
    A& operator=(A&&) = default;
};

struct B
{
    B() = default;
    ~B() = default;

    B(const B&) = default;
    B& operator=(const B&) = default;
};

struct C
{
    C() = default;
    // deliberately non-trivial: the trait tests assert that C is neither drop- nor copyable
    ~C() {}

    C(C&&) = default;
    C& operator=(C&&) = default;
};

template <typename T>
struct X
{
    T m_t;

    X() = default;

    ~X()
        requires(trait::tv_drop_<T>)
    = default;
    ~X() {}

    X(const X& _ [[maybe_unused]]
    )
    requires(trait::tv_copy_<T>) = default;
    X(X&& _ [[maybe_unused]]
    )
    requires(!trait::tv_copy_<T>) {
    }
};

IB_TEST(trait_drop)
{
    static_assert(trait::tv_drop_<A>);
    static_assert(trait::tv_drop_<X<A>>);

    static_assert(trait::tv_drop_<B>);
    static_assert(trait::tv_drop_<X<B>>);

    static_assert(!trait::tv_drop_<C>);
    static_assert(!trait::tv_drop_<X<C>>);
}

IB_TEST(trait_copy)
{
    static_assert(trait::tv_copy_<A>);
    static_assert(trait::tv_copy_<X<A>>);

    static_assert(trait::tv_copy_<B>);
    static_assert(trait::tv_copy_<X<B>>);

    static_assert(!trait::tv_copy_<C>);
    static_assert(!trait::tv_copy_<X<C>>);
}

}  // namespace ib::trait::test
