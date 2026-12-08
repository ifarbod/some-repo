// SPDX-FileCopyrightText: 2026 iFarbod
//
// SPDX-License-Identifier: LicenseRef-Proprietary

#pragma once

#include "ib/macros.hpp"

#include "ib/core/mod.hpp"

namespace ib::trait
{

template <typename U>
struct Type
{
    using T = U;
};

template <typename T>
using arg_t = typename Type<T>::T;

template <auto X>
struct const_t
{
    static constexpr auto VALUE = X;
};

template <typename T>
concept enum_ = __is_enum(T);

template <typename T>
concept class_ = __is_class(T);

#if COMPILER(CLANG) || COMPILER(GCC)
template <typename T, typename U>
concept same_ = __is_same(T, U);
#else
template <typename T, typename U>
concept same_ = __is_convertible_to(Type<T>*, Type<U>*);
#endif

template <typename T, typename U>
concept not_ = !same_<T, U>;

template <typename T, typename... U>
concept any_ = (same_<T, U> || ...);

template <typename T>
concept sint_ = any_<T, signed char, short, int, long, long long>;

template <typename T>
concept uint_ = any_<T, unsigned char, unsigned short, unsigned int, unsigned long, unsigned long long>;

template <typename T>
concept int_ = sint_<T> || uint_<T>;

template <typename T>
concept flt_ = any_<T, float, double>;

template <typename T>
concept num_ = int_<T> || flt_<T>;

template <typename T>
concept void_ = same_<void, T>;

template <typename T>
concept tv_copy_ = __is_trivially_copyable(T);

#if COMPILER(CLANG)
template <typename T>
concept tv_drop_ = __is_trivially_destructible(T);
#else
template <typename T>
concept tv_drop_ = __has_trivial_destructor(T);
#endif

template <typename Trait>
struct Dyn : Trait::Impl, Trait
{
public:
    Dyn(const Dyn&) = default;

    template <typename X>
    Dyn(X& x) : Trait::Impl{&Trait::template VTBL<X>, &x}
    {
    }
};

template <typename... Args>
struct ArgsList;

template <typename T>
struct TypeTraits
{
    using remove_pointer = T;
    using decay = T;
    using ClassType = void;
    using ArgsPack = ArgsList<>;
    using ReturnType = void;
    static constexpr usize ArgsCount = 0;
    static constexpr bool isFunc = false;
    static constexpr bool isPointer = false;
    static constexpr bool isMember = false;
    static constexpr bool isBorrow = false;
    static constexpr bool isConst = false;
};

template <typename R, typename... Args>
struct TypeTraits<R(Args...)>
{
    using T = R(Args...);
    using remove_pointer = T;
    using decay = T;
    using ClassType = void;
    using ArgsPack = ArgsList<Args...>;
    using ReturnType = R;
    static constexpr usize ArgsCount = sizeof...(Args);
    static constexpr bool isFunc = true;
    static constexpr bool isMember = false;
    static constexpr bool isPointer = false;
    static constexpr bool isBorrow = false;
    static constexpr bool isConst = false;
};

// Free functions
template <typename R, typename... Args>
struct TypeTraits<R (*)(Args...)> : TypeTraits<R(Args...)>
{
    using decay = R (*)(Args...);
    static constexpr bool isPointer = true;
};

template <typename R, typename... Args>
struct TypeTraits<R (&)(Args...)> : TypeTraits<R (*)(Args...)>
{
    static constexpr bool isPointer = false;
    static constexpr bool isBorrow = true;
};

// Member functions
template <typename C, typename R, typename... Args>
struct TypeTraits<R (C::*)(Args...)>
{
    using T = R (C::*)(Args...);
    using remove_pointer = R(Args...);
    using decay = T;
    using ClassType = C;
    using ArgsPack = ArgsList<Args...>;
    using ReturnType = R;
    static constexpr usize ArgsCount = sizeof...(Args);
    static constexpr bool isFunc = true;
    static constexpr bool isMember = true;
    static constexpr bool isPointer = true;
    static constexpr bool isBorrow = false;
    static constexpr bool isConst = false;
};

template <typename C, typename R, typename... Args>
struct TypeTraits<R (C::*)(Args...) const> : TypeTraits<R (C::*)(Args...)>
{
    static constexpr bool isConst = true;
};

// References to any of the above
template <typename F>
struct TypeTraits<F&> : TypeTraits<F>
{
    static constexpr bool isBorrow = true;
};

template <typename F>
struct TypeTraits<F&&> : TypeTraits<F>
{
    static constexpr bool isBorrow = true;
};

template <typename T>
struct TypeTraits<T*> : TypeTraits<T>
{
    using decay = T*;
    static constexpr bool isPointer = true;
};

template <typename T>
struct TypeTraits<T**> : TypeTraits<T*>
{
    using remove_pointer = T*;
};

template <typename T>
struct TypeTraits<T[]> : TypeTraits<T*>
{
};

template <typename T, usize N>
struct TypeTraits<T[N]> : TypeTraits<T[]>
{
};

template <typename T>
struct TypeTraits<const T> : TypeTraits<T>
{
    static constexpr bool isConst = true;
};

// Member Variables
template <typename C, typename T>
struct TypeTraits<T C::*> : TypeTraits<T*>
{
    using remove_pointer = T C::*;
    using decay = T C::*;
    using ClassType = C;
    static constexpr bool isMember = true;
};

template <typename T>
using class_from_ = typename TypeTraits<T>::ClassType;

template <typename T>
concept is_pointer_ = TypeTraits<T>::isPointer;

template <typename T>
concept is_func_ = TypeTraits<T>::isFunc;

template <typename T>
concept is_member_ = TypeTraits<T>::isMember;

template <typename T>
concept is_member_func_ = is_member_<T> && is_func_<T>;

template <typename T>
concept is_member_object_ = is_member_<T> && !is_func_<T>;

template <typename T>
using decay_ = typename TypeTraits<T>::decay;

template <typename T>
using remove_pointer_ = typename TypeTraits<T>::remove_pointer;

template <typename T>
using returns_ = typename TypeTraits<T>::ReturnType;

template <typename F, typename... Args>
concept is_invocable_ = requires(F&& fn, Args&&... args) { fn(args...); };

}  // namespace ib::trait

namespace ib
{
using trait::class_;
using trait::enum_;
using trait::same_;

using trait::tv_copy_;
using trait::tv_drop_;

using trait::flt_;
using trait::int_;
using trait::sint_;
using trait::uint_;

using trait::Dyn;
}  // namespace ib
