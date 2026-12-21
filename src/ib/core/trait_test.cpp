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

// a trait with one function, and a type that implements it
struct Valued
{
    struct Impl;
    struct Vtbl
    {
        i32 (*value)(void*);
    };

    template <typename T>
    static constexpr auto VTBL = Vtbl{
        .value = [](void* x) { return static_cast<T*>(x)->value(); },
    };
};

struct Valued::Impl
{
    const Vtbl* m_vtbl;
    void* m_impl;

public:
    auto value() -> i32 { return (m_vtbl->value)(m_impl); }
};

struct Seven
{
    auto value() -> i32 { return 7; }
};

// what a constructor does that stores a `Dyn` it was passed by value
static auto stored(Dyn<Valued> param IB_LIFETIMEBOUND) -> Dyn<Valued>
{
    auto member = param;
    return member;
}

IB_TEST(dyn_refers_to_the_object)
{
    auto seven = Seven{};
    auto dyn = Dyn<Valued>{seven};
    ib::assert_(dyn.m_impl == &seven, "a Dyn points at the object it was made from");
    ib::assert_eq(dyn.value(), 7);
}

IB_TEST(dyn_copy_refers_to_the_same_object)
{
    auto seven = Seven{};
    auto first = Dyn<Valued>{seven};

    // a copy of a Dyn that is not const: it has to point at the object, not at the Dyn it was copied from
    auto second = first;
    ib::assert_(second.m_impl == &seven, "the copy points at the object");
    ib::assert_(second.m_vtbl == first.m_vtbl, "the copy calls the object's functions directly");
    ib::assert_eq(second.value(), 7);

    auto third = Dyn<Valued>{first};
    ib::assert_(third.m_impl == &seven, "a copy made with braces points at the object");

    // the copy outlives the Dyn it was made from
    auto kept = stored(first);
    ib::assert_(kept.m_impl == &seven, "a stored copy points at the object, not at a parameter");
    ib::assert_eq(kept.value(), 7);
}

}  // namespace ib::trait::test
