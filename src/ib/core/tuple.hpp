// SPDX-FileCopyrightText: 2026 iFarbod
//
// SPDX-License-Identifier: LicenseRef-Proprietary

#pragma once

#include "ib/core/cmp.hpp"
#include "ib/core/mem.hpp"
#include "ib/core/ops.hpp"

/// a tuple with the traits that Rust's has, and the functions of the tuples of C++ libraries.
///
/// the elements are in one base class each, a `Leaf` with their index. so there is no limit to their number, and the
/// ones of empty types take no space. they are accessed with `t.get<0>()` or `get<0>(t)`, or by their type with
/// `get<T>(t)`. the approach is the one of libCat, EASTL and Ladybird's AK.
///
/// `const auto [a, b] = t` works too: for that `std::tuple_size` and `std::tuple_element` are specialized at the end of
/// this file, without a header of the standard library.
namespace ib::tuple
{

template <typename... T>
struct Tuple;

namespace detail
{

// for the overloads that are not a copy of something else
struct Init
{
};

template <typename T, typename U>
constexpr auto init_with(U&& val IB_LIFETIMEBOUND) -> decltype(auto)
{
    if constexpr (trait::num_<T>)
    {
        return static_cast<T>(val);
    }
    else
    {
        return static_cast<U&&>(val);
    }
}

template <usize I, typename T, bool IS_EMPTY = __is_empty(T) && !__is_final(T)>
struct Leaf
{
    T m_val;

public:
    constexpr Leaf() : m_val() {}

    template <typename U>
    constexpr Leaf(Init, U&& val) : m_val(detail::init_with<T>(static_cast<U&&>(val)))
    {
    }

    // not bound to the lifetime, because `T` may be a reference
    static constexpr auto of(Leaf& self) -> T& { return self.m_val; }

    // const, but not for references
    static constexpr auto of(const Leaf& self) -> const T& { return self.m_val; }
};

// a base takes no space if it is empty. a member with `no_unique_address` does not make its class empty with MSVC's ABI
template <usize I, typename T>
struct Leaf<I, T, true> : private T
{
    constexpr Leaf() : T() {}

    template <typename U>
    constexpr Leaf(Init, U&& val) : T(static_cast<U&&>(val))
    {
    }

    static constexpr auto of(Leaf& self) -> T& { return self; }

    static constexpr auto of(const Leaf& self) -> const T& { return self; }
};

// not a specialization for the indices: MSVC ignores `empty_bases` on one
template <typename... L>
struct IB_EMPTY_BASES Leaves : L...
{
    constexpr Leaves() = default;

    template <typename... U>
    constexpr Leaves(Init init, U&&... vals) : L(init, static_cast<U&&>(vals))...
    {
    }
};

template <typename I, typename... T>
struct LeavesOf;

template <usize... I, typename... T>
struct LeavesOf<Ints<usize, I...>, T...>
{
    using Out = Leaves<Leaf<I, T>...>;
};

template <typename... T>
using LeavesFor = typename LeavesOf<ops::IndicesFor<sizeof...(T)>, T...>::Out;

// the types by index, which works for types that are not complete

template <usize I, typename T>
struct Tag
{
};

template <typename I, typename... T>
struct Tags;

template <usize... I, typename... T>
struct Tags<Ints<usize, I...>, T...> : Tag<I, T>...
{
};

template <usize I, typename T>
auto tag_at(const Tag<I, T>&) -> trait::Type<T>;

template <usize I, typename... U>
using At = typename decltype(detail::tag_at<I>(ops::declval<Tags<ops::IndicesFor<sizeof...(U)>, U...>>()))::T;

template <typename X, typename... T>
constexpr auto count_of() -> usize
{
    return (usize{0} + ... + (trait::same_<X, T> ? 1 : 0));
}

template <typename X, typename... T>
constexpr auto index_of() -> usize
{
    static_assert(detail::count_of<X, T...>() != 0, "Tuple::get: the tuple has no element of this type");
    static_assert(detail::count_of<X, T...>() < 2, "Tuple::get: several elements have this type, use the index");
    auto res = usize{0};
    IB_DISCARD(((trait::same_<X, T> || (++res, false)) || ...));
    return res;
}

template <typename T>
auto decay(T) -> trait::Type<T>;

template <typename T>
using Decay = typename decltype(detail::decay(ops::declval<T>()))::T;

template <typename T>
inline constexpr bool IS_TUPLE = false;
template <typename... T>
inline constexpr bool IS_TUPLE<Tuple<T...>> = true;
template <typename T>
inline constexpr bool IS_TUPLE<const T> = IS_TUPLE<T>;
template <typename T>
inline constexpr bool IS_TUPLE<T&> = IS_TUPLE<T>;
template <typename T>
inline constexpr bool IS_TUPLE<T&&> = IS_TUPLE<T>;

template <typename T>
concept clone_ = trait::ref_<T> || mem::clone_<T>;

}  // namespace detail

/// a `Tuple`, or a reference to one
template <typename T>
concept tuple_ = detail::IS_TUPLE<T>;

// MARK: traits

// incomplete for all other types, also if they are const: with `using namespace ib` in the global namespace, GCC finds
// this one when it looks for `std::tuple_size`, for the structured bindings of any type
template <typename T>
struct tuple_size;

template <typename... T>
struct tuple_size<Tuple<T...>>
{
    static constexpr usize value = sizeof...(T);
};

template <typename T>
    requires requires { tuple_size<T>::value; }
struct tuple_size<const T> : tuple_size<T>
{
};

template <typename T>
    requires requires { tuple_size<T>::value; }
struct tuple_size<T&> : tuple_size<T>
{
};

template <typename T>
    requires requires { tuple_size<T>::value; }
struct tuple_size<T&&> : tuple_size<T>
{
};

template <typename T>
inline constexpr usize tuple_size_v = tuple_size<T>::value;

/// the type of an element. the one of a const tuple is const, and the one of a reference to a tuple is a reference
template <usize I, typename T>
struct tuple_element;

template <usize I, typename... T>
struct tuple_element<I, Tuple<T...>>
{
    static_assert(I < sizeof...(T), "tuple_element: the index is out of range");
    using type = detail::At<I, T...>;
};

template <usize I, typename T>
struct tuple_element<I, const T>
{
    using type = const typename tuple_element<I, T>::type;
};

template <usize I, typename T>
struct tuple_element<I, T&>
{
    using type = typename tuple_element<I, T>::type&;
};

template <usize I, typename T>
struct tuple_element<I, T&&>
{
    using type = typename tuple_element<I, T>::type&&;
};

template <usize I, typename T>
using tuple_element_t = typename tuple_element<I, T>::type;

/// how many elements of a tuple have the type `X`. `get<X>` needs exactly one
template <typename X, typename T>
inline constexpr usize tuple_count_v = 0;

template <typename X, typename... T>
inline constexpr usize tuple_count_v<X, Tuple<T...>> = detail::count_of<X, T...>();

// MARK: Tuple

template <typename... T>
struct IB_EMPTY_BASES Tuple : detail::LeavesFor<T...>
{
    using Inn = detail::LeavesFor<T...>;

    template <usize I>
    using Elem = detail::At<I, T...>;

    template <usize I>
    using Leaf = detail::Leaf<I, Elem<I>>;

    static constexpr bool HAS_REF = (trait::ref_<T> || ...);

public:
    static constexpr u32 COUNT = sizeof...(T);

    /// see `trait::assigns_through_`
    static constexpr bool ASSIGNS_THROUGH = HAS_REF;

public:
    constexpr Tuple()
        requires(trait::from_<T> && ...)
        : Inn()
    {
    }

    /// the elements by value, so everything that converts to them implicitly is accepted, `{}` included
    constexpr Tuple(T... args) : Inn(detail::Init{}, static_cast<T&&>(args)...) {}

    /// for elements that only convert explicitly
    template <typename... U>
        requires(sizeof...(U) == sizeof...(T) && (trait::from_<T, U&&> && ...) && !(trait::into_<U&&, T> && ...) &&
                 !(sizeof...(T) == 1 && (tuple_<U> || ...)))
    constexpr explicit Tuple(U&&... args) : Inn(detail::Init{}, static_cast<U&&>(args)...)
    {
    }

    template <typename... U>
        requires(sizeof...(U) == sizeof...(T) && !trait::same_<Tuple<U...>, Tuple> &&
                 (trait::from_<T, const U&> && ...) &&
                 (sizeof...(T) != 1 || !(trait::from_<T, const Tuple<U...>&> || ...)))
    constexpr explicit(!(trait::into_<const U&, T> && ...)) Tuple(const Tuple<U...>& other)
        : Tuple(detail::Init{}, other, ops::IndicesFor<sizeof...(T)>{})
    {
    }

    template <typename... U>
        requires(sizeof...(U) == sizeof...(T) && !trait::same_<Tuple<U...>, Tuple> && (trait::from_<T, U&&> && ...) &&
                 (sizeof...(T) != 1 || !(trait::from_<T, Tuple<U...>&&> || ...)))
    constexpr explicit(!(trait::into_<U&&, T> && ...)) Tuple(Tuple<U...>&& other)
        : Tuple(detail::Init{}, mem::move(other), ops::IndicesFor<sizeof...(T)>{})
    {
    }

    Tuple(const Tuple&) = default;
    Tuple(Tuple&&) = default;
    ~Tuple() = default;

    Tuple& operator=(const Tuple&)
        requires(!HAS_REF)
    = default;
    Tuple& operator=(Tuple&&)
        requires(!HAS_REF)
    = default;

    /// assigns to what the references refer to
    constexpr Tuple& operator=(const Tuple& other)
        requires(HAS_REF && (trait::assign_<T&, const T&> && ...))
    {
        return this->assign(other);
    }

    constexpr Tuple& operator=(Tuple&& other)
        requires(HAS_REF && (trait::assign_<T&, T&&> && ...))
    {
        return this->assign(mem::move(other));
    }

    // declared, because clang does not take a class without any assignment as trivially copyable
    Tuple& operator=(const Tuple&)
        requires(HAS_REF && !((trait::assign_<T&, const T&> && ...) || (trait::assign_<T&, T&&> && ...)))
    = IB_DECL_DELETE("a reference in the tuple refers to something that is not assignable");

    template <typename... U>
        requires(
            sizeof...(U) == sizeof...(T) && !trait::same_<Tuple<U...>, Tuple> && (trait::assign_<T&, const U&> && ...))
    constexpr Tuple& operator=(const Tuple<U...>& other)
    {
        return this->assign(other);
    }

    template <typename... U>
        requires(sizeof...(U) == sizeof...(T) && !trait::same_<Tuple<U...>, Tuple> && (trait::assign_<T&, U&&> && ...))
    constexpr Tuple& operator=(Tuple<U...>&& other)
    {
        return this->assign(mem::move(other));
    }

public:
    static constexpr auto size() -> usize { return sizeof...(T); }

    // a reference in a tuple outlives the tuple, so only the accesses to values are bound to its lifetime

    template <usize I>
        requires(!trait::ref_<Elem<I>>)
    constexpr auto get() & IB_LIFETIMEBOUND -> Elem<I>&
    {
        return Leaf<I>::of(static_cast<Leaf<I>&>(*this));
    }

    template <usize I>
        requires(!trait::ref_<Elem<I>>)
    constexpr auto get() const & IB_LIFETIMEBOUND -> const Elem<I>&
    {
        return Leaf<I>::of(static_cast<const Leaf<I>&>(*this));
    }

    template <usize I>
        requires(!trait::ref_<Elem<I>>)
    constexpr auto get() && IB_LIFETIMEBOUND -> Elem<I>&&
    {
        return static_cast<Elem<I>&&>(Leaf<I>::of(static_cast<Leaf<I>&>(*this)));
    }

    template <usize I>
        requires(!trait::ref_<Elem<I>>)
    constexpr auto get() const && IB_LIFETIMEBOUND -> const Elem<I>&&
    {
        return static_cast<const Elem<I>&&>(Leaf<I>::of(static_cast<const Leaf<I>&>(*this)));
    }

    template <usize I>
        requires(trait::ref_<Elem<I>>)
    constexpr auto get() const& -> Elem<I>&
    {
        return Leaf<I>::of(static_cast<const Leaf<I>&>(*this));
    }

    template <usize I>
        requires(trait::ref_<Elem<I>>)
    constexpr auto get() const&& -> Elem<I>&&
    {
        return static_cast<Elem<I>&&>(Leaf<I>::of(static_cast<const Leaf<I>&>(*this)));
    }

    /// the only element of the type `X`
    template <typename X>
    constexpr auto get(this auto&& self) -> decltype(auto)
    {
        return static_cast<decltype(self)&&>(self).template get<detail::index_of<X, T...>()>();
    }

    /// calls `f` with every element, the ones of an rvalue are rvalues
    constexpr void for_each(this auto&& self, auto&& f)
    {
        ops::with_indices<sizeof...(T)>(
            [&]<usize... I>() { (IB_DISCARD(f(static_cast<decltype(self)&&>(self).template get<I>())), ...); });
    }

    /// calls `f` with all elements
    constexpr auto apply(this auto&& self, auto&& f) -> decltype(auto)
    {
        return ops::with_indices<sizeof...(T)>([&]<usize... I>() -> decltype(auto)
            { return static_cast<decltype(f)&&>(f)(static_cast<decltype(self)&&>(self).template get<I>()...); });
    }

    constexpr void swap(Tuple& other)
    {
        ops::with_indices<sizeof...(T)>(
            [&]<usize... I>() { (mem::swap(this->template get<I>(), other.template get<I>()), ...); });
    }

public:
    // trait: Clone
    constexpr auto clone() const -> Tuple
        requires(detail::clone_<T> && ...)
    {
        return ops::with_indices<sizeof...(T)>(
            [&]<usize... I>()
            {
                const auto item = [&]<usize J>(trait::const_t<J>) -> Elem<J>
                {
                    if constexpr (trait::ref_<Elem<J>>)
                    {
                        return static_cast<Elem<J>>(this->template get<J>());
                    }
                    else
                    {
                        return mem::clone(this->template get<J>());
                    }
                };
                return Tuple(item(trait::const_t<I>{})...);
            });
    }

    // trait: fmt::Display
    void fmt(auto& f) const
    {
        auto imp = f.debug_tuple("");
        this->for_each([&](const auto& val) { imp.field(val); });
        imp.finish();
    }

    // trait: Hash
    void hash(auto& state) const
    {
        this->for_each([&](const auto& e) { state.write_any(e); });
    }

    // trait: Extend, for a tuple of containers and an iterator of tuples
    void extend(auto&& iter)
    {
        static_cast<decltype(iter)&&>(iter).for_each(
            [&](auto&& x)
            {
                ops::with_indices<sizeof...(T)>([&]<usize... I>()
                    { (IB_DISCARD(this->template get<I>().push(mem::move(x).template get<I>())), ...); });
            });
    }

    // trait: ops::Eq
    template <typename... U>
        requires(sizeof...(U) == sizeof...(T))
    constexpr auto operator==(const Tuple<U...>& other) const -> bool
    {
        return ops::with_indices<sizeof...(T)>(
            [&]<usize... I>() { return ((this->template get<I>() == other.template get<I>()) && ...); });
    }

    // trait: ops::Ord, lexicographic
    template <typename... U>
        requires(sizeof...(U) == sizeof...(T) && (cmp::order_<T, U> && ...))
    constexpr auto operator<=>(const Tuple<U...>& other) const -> cmp::Order
    {
        auto res = cmp::Order{0};
        ops::with_indices<sizeof...(T)>([&]<usize... I>()
            { IB_DISCARD(((res = cmp::compare(this->template get<I>(), other.template get<I>()), res == 0) && ...)); });
        return res;
    }

private:
    template <typename O, usize... I>
    constexpr Tuple(detail::Init init, O&& other, Ints<usize, I...>)
        : Inn(init, static_cast<O&&>(other).template get<I>()...)
    {
    }

    template <typename O>
    constexpr auto assign(O&& other) -> Tuple&
    {
        ops::with_indices<sizeof...(T)>([&]<usize... I>()
            { (IB_DISCARD(this->template get<I>() = static_cast<O&&>(other).template get<I>()), ...); });
        return *this;
    }
};

template <>
struct Tuple<>
{
    static constexpr u32 COUNT = 0;

public:
    static constexpr auto size() -> usize { return 0; }

    template <usize I>
    void get() const = IB_DECL_DELETE("the tuple has no elements");

    constexpr void for_each(auto&&) const {}

    constexpr auto apply(auto&& f) const -> decltype(auto) { return static_cast<decltype(f)&&>(f)(); }

    constexpr void swap(Tuple&) {}

    constexpr auto clone() const -> Tuple { return {}; }

    // trait: fmt::Display
    void fmt(auto& f) const { f.write_str("()"); }

    // trait: Hash
    void hash(auto&) const {}

    // trait: ops::Eq
    constexpr auto operator==(const Tuple&) const -> bool { return true; }

    // trait: ops::Ord
    constexpr auto operator<=>(const Tuple&) const -> cmp::Order { return 0; }
};

template <typename... T>
Tuple(T...) -> Tuple<T...>;

// MARK: get

template <usize I, tuple_ T>
constexpr auto get(T&& t) -> decltype(auto)
{
    static_assert(I < tuple_size_v<T>, "get: the index is out of range");
    return static_cast<T&&>(t).template get<I>();
}

/// the only element of the type `X`
template <typename X, tuple_ T>
constexpr auto get(T&& t) -> decltype(auto)
{
    return static_cast<T&&>(t).template get<X>();
}

// MARK: functions

/// takes any assignment and does nothing, for the elements that `tie` does not need
struct Ignore
{
    constexpr auto operator=(const auto&) const -> const Ignore& { return *this; }
};

inline constexpr auto ignore = Ignore{};

/// a tuple of references: `tie(a, b) = f()` assigns to the variables
template <typename... T>
constexpr auto tie(T&... args) -> Tuple<T&...>
{
    return Tuple<T&...>(args...);
}

/// a tuple of values: references and const are removed, arrays become pointers.
/// the library has no reference wrapper that could be unwrapped, name the type for references: `Tuple<T&>{x}`
template <typename... T>
constexpr auto make_tuple(T&&... args) -> Tuple<detail::Decay<T>...>
{
    return Tuple<detail::Decay<T>...>(static_cast<T&&>(args)...);
}

/// a tuple of references to the arguments, to pass them on. it must not outlive them
template <typename... T>
constexpr auto forward_as_tuple(T&&... args) -> Tuple<T&&...>
{
    return Tuple<T&&...>(static_cast<T&&>(args)...);
}

/// calls `f` with the elements of a tuple
template <typename F, tuple_ T>
constexpr auto apply(F&& f, T&& t) -> decltype(auto)
{
    return static_cast<T&&>(t).apply(static_cast<F&&>(f));
}

/// a `T` that is constructed from the elements of a tuple
template <typename T, tuple_ U>
constexpr auto make_from_tuple(U&& t) -> T
{
    return static_cast<U&&>(t).apply([](auto&&... x) -> T { return T(static_cast<decltype(x)&&>(x)...); });
}

template <typename T>
constexpr auto swap(T& a, T& b) -> void
    requires(tuple_<T>)
{
    a.swap(b);
}

namespace detail
{

template <typename... T>
struct Cat;

template <typename... A>
struct Cat<Tuple<A...>>
{
    using Out = Tuple<A...>;
};

template <typename... A, typename... B, typename... Rest>
struct Cat<Tuple<A...>, Tuple<B...>, Rest...> : Cat<Tuple<A..., B...>, Rest...>
{
};

// `done` has references to the elements of the tuples before, so every element is only moved once
template <typename Out, typename... Done>
constexpr auto cat(Tuple<Done...> done) -> Out
{
    return mem::move(done).apply([](auto&&... x) -> Out { return Out(static_cast<decltype(x)&&>(x)...); });
}

template <typename Out, typename... Done, typename T, typename... Rest>
constexpr auto cat(Tuple<Done...> done, T&& next, Rest&&... rest) -> Out
{
    return ops::with_indices<tuple_size_v<T>>(
        [&]<usize... I>() -> Out
        {
            return mem::move(done).apply(
                [&](auto&&... x) -> Out
                {
                    using All = Tuple<decltype(x)..., decltype(static_cast<T&&>(next).template get<I>())...>;
                    return detail::cat<Out>(
                        All(static_cast<decltype(x)&&>(x)..., static_cast<T&&>(next).template get<I>()...),
                        static_cast<Rest&&>(rest)...);
                });
        });
}

}  // namespace detail

/// a tuple of the elements of all tuples
template <tuple_... T>
constexpr auto tuple_cat(T&&... tuples) -> typename detail::Cat<Tuple<>, detail::Decay<T>...>::Out
{
    using Out = typename detail::Cat<Tuple<>, detail::Decay<T>...>::Out;
    return detail::cat<Out>(Tuple<>{}, static_cast<T&&>(tuples)...);
}

}  // namespace ib::tuple

namespace ib
{
using tuple::apply;
using tuple::forward_as_tuple;
using tuple::get;
using tuple::ignore;
using tuple::make_from_tuple;
using tuple::make_tuple;
using tuple::tie;
using tuple::Tuple;
using tuple::tuple_cat;
using tuple::tuple_element;
using tuple::tuple_element_t;
using tuple::tuple_size;
using tuple::tuple_size_v;
}  // namespace ib

// MARK: structured bindings

// the language looks for these two templates in `std`. they are only declared here, so that <utility> is not needed,
// and a file can still include it. libc++ has them in an inline namespace, which is only known after one of its
// headers: with libc++, include the headers of the standard library first
#if defined(_LIBCPP_BEGIN_NAMESPACE_STD)
_LIBCPP_BEGIN_NAMESPACE_STD
#else
namespace std
{
#endif

template <typename T>
struct tuple_size;

template <usize I, typename T>
struct tuple_element;

template <typename... T>
struct tuple_size<ib::tuple::Tuple<T...>>
{
    static constexpr usize value = sizeof...(T);
};

template <typename... T>
struct tuple_size<const ib::tuple::Tuple<T...>>
{
    static constexpr usize value = sizeof...(T);
};

template <usize I, typename... T>
struct tuple_element<I, ib::tuple::Tuple<T...>>
{
    using type = ib::tuple::tuple_element_t<I, ib::tuple::Tuple<T...>>;
};

template <usize I, typename... T>
struct tuple_element<I, const ib::tuple::Tuple<T...>>
{
    using type = ib::tuple::tuple_element_t<I, const ib::tuple::Tuple<T...>>;
};

#if defined(_LIBCPP_BEGIN_NAMESPACE_STD)
_LIBCPP_END_NAMESPACE_STD
#else
}  // namespace std
#endif
