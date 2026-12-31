// SPDX-FileCopyrightText: 2026 iFarbod
//
// SPDX-License-Identifier: LicenseRef-Proprietary

#pragma once

#include "ib/core/mod.hpp"
#include "ib/macros.hpp"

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
concept tv_copy_ = __is_trivially_copyable(T);

#if COMPILER(CLANG)
template <typename T>
concept tv_drop_ = __is_trivially_destructible(T);
#else
template <typename T>
concept tv_drop_ = __has_trivial_destructor(T);
#endif

template <typename T>
inline constexpr bool IS_REF = false;
template <typename T>
inline constexpr bool IS_REF<T&> = true;
template <typename T>
inline constexpr bool IS_REF<T&&> = true;

template <typename T>
concept ref_ = IS_REF<T>;

/// a `T` is constructed from values of these types
template <typename T, typename... From>
concept from_ = __is_constructible(T, From...);

/// a value of type `From` is assigned to a `T`
template <typename T, typename From>
concept assign_ = __is_assignable(T, From);

/// converts implicitly
template <typename From, typename To>
concept into_ = requires(void (*f)(To), From (*x)()) { f(x()); };

/// a type of references, of which the assignment changes what they refer to, like `Tuple<T&>`
template <typename T>
concept assigns_through_ = requires { requires T::ASSIGNS_THROUGH; };

template <typename Trait>
struct IB_GSL_POINTER Dyn : Trait::Impl, Trait
{
public:
    Dyn(const Dyn&) = default;

    // Refers to `x`. A `Dyn` is left to the copy constructor: wrapped by this one, the copy would refer to the
    // `Dyn` it was made from, which may be a parameter or a temporary, instead of the object behind it.
    template <typename X>
        requires(not_<X, Dyn>)
    Dyn(X& x) : Trait::Impl{&Trait::template VTBL<X>, &x}
    {
    }
};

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
