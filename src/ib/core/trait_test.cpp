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

struct SampleClass
{
};

using FunctionType = void(i32);
using MemberVarPtr = i32 SampleClass::*;
using MemberFuncPtr = void (SampleClass::*)() const;

IB_TEST(trait_class_from)
{
    static_assert(same_<class_from_<MemberVarPtr>, SampleClass>);
    static_assert(same_<class_from_<MemberFuncPtr>, SampleClass>);

    static_assert(same_<class_from_<i32>, void>);
    static_assert(same_<class_from_<SampleClass>, void>);
    static_assert(same_<class_from_<FunctionType>, void>);
}

IB_TEST(trait_is_pointer)
{
    static_assert(is_pointer_<i32*>);
    static_assert(is_pointer_<const A*>);
    static_assert(is_pointer_<SampleClass**>);
    static_assert(is_pointer_<i32[]>);
    static_assert(is_pointer_<MemberVarPtr>);
    static_assert(is_pointer_<MemberFuncPtr>);

    static_assert(!is_pointer_<A>);
    static_assert(!is_pointer_<i32>);
    static_assert(!is_pointer_<i32&>);
    static_assert(!is_pointer_<FunctionType>);
}

IB_TEST(trait_is_func)
{
    static_assert(is_func_<void()>);
    static_assert(is_func_<i32(double, char)>);
    static_assert(is_func_<FunctionType>);
    static_assert(is_func_<void (*)()>);

    static_assert(!is_func_<SampleClass>);
    static_assert(!is_func_<i32>);
}

IB_TEST(trait_is_member)
{
    static_assert(is_member_<MemberVarPtr>);
    static_assert(is_member_<MemberFuncPtr>);
    static_assert(is_member_<i32 SampleClass::*>);

    static_assert(!is_member_<FunctionType>);
    static_assert(!is_member_<i32*>);
    static_assert(!is_member_<SampleClass*>);
    static_assert(!is_member_<i32>);
}

IB_TEST(trait_decay)
{
    static_assert(same_<decay_<i32>, i32>);
    static_assert(same_<decay_<i32&>, i32>);
    static_assert(same_<decay_<const i32>, i32>);
    static_assert(same_<decay_<SampleClass>, SampleClass>);
    static_assert(same_<decay_<i32[5]>, i32*>);

    static_assert(same_<decay_<FunctionType>, FunctionType>);
    static_assert(same_<decay_<MemberVarPtr>, MemberVarPtr>);
    static_assert(same_<decay_<MemberFuncPtr>, void (SampleClass::*)()>);
}

IB_TEST(trait_remove_pointer)
{
    static_assert(same_<remove_pointer_<i32*>, i32>);
    static_assert(same_<remove_pointer_<i32**>, i32*>);
    static_assert(same_<remove_pointer_<void (*)(i32)>, FunctionType>);
    static_assert(same_<remove_pointer_<SampleClass*>, SampleClass>);

    static_assert(same_<remove_pointer_<i32>, i32>);
    static_assert(same_<remove_pointer_<MemberVarPtr>, MemberVarPtr>);
}

IB_TEST(trait_returns)
{
    static_assert(same_<returns_<FunctionType>, void>);
    static_assert(same_<returns_<MemberFuncPtr>, void>);
    static_assert(same_<returns_<i32 (*)()>, i32>);
    static_assert(same_<returns_<i32()>, i32>);

    static_assert(same_<returns_<SampleClass>, void>);
    static_assert(same_<returns_<MemberVarPtr>, void>);
}

}  // namespace ib::trait::test
