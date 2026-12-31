// SPDX-FileCopyrightText: 2026 iFarbod
//
// SPDX-License-Identifier: LicenseRef-Proprietary

#pragma once

#include "ib/core/slice.hpp"

/// a port of Rust's array, `[T; N]`, and of the module `core::array`, as of Rust 1.101.
///
/// of the array: as_slice, as_mut_slice, each_ref, each_mut, map, try_map, split_array_ref, split_array_mut,
/// rsplit_array_ref and rsplit_array_mut. of the module: from_fn, try_from_fn, from_ref, from_mut, repeat and IntoIter.
/// of the slice that an array derefs to: the accessors, splits, chunks, swaps, rotations and searches.
///
/// what differs from Rust:
/// - `operator[]` with an index is not checked, `get` and `at` are the checked accesses.
/// - there are no arrays of references in C++: `each_ref` and `each_mut` give pointers.
/// - `collect` needs a container that grows, use `Array::from_iter`.
/// - `zip` was removed from Rust before it was stable, it is here because it is useful.
namespace ib::array
{

using slice::Range;

template <typename T, usize N>
struct Array;

namespace detail
{

template <typename T, usize N>
struct Storage
{
    using Type = T[N];
};

// C++ has no arrays without elements
template <typename T>
struct Storage<T, 0>
{
    struct Type
    {
    };
};

template <typename F, usize... I>
constexpr auto with_indices(F&& f, trait::Type<Ints<usize, I...>>) -> decltype(auto)
{
    return f.template operator()<I...>();
}

#if COMPILER(GCC) && !COMPILER(CLANG)
template <usize N>
using Indices = Ints<usize, __integer_pack(N)...>;
#else
template <usize N>
using Indices = __make_integer_seq<Ints, usize, N>;
#endif

/// calls `f.template operator()<0, 1, .., N - 1>()`
template <usize N, typename F>
constexpr auto with_indices(F&& f) -> decltype(auto)
{
    return detail::with_indices(f, trait::Type<Indices<N>>{});
}

/// an array that is filled one element after another, and that may stay incomplete
template <typename T, usize N>
struct Partial
{
    union
    {
        typename Storage<T, N>::Type m_buf;
    };
    usize m_len = 0;

public:
    Partial() {}
    ~Partial()
    {
        if constexpr (N != 0)
        {
            ptr::drop_in_place(m_buf, m_len);
        }
    }
    Partial(const Partial&) = IB_DECL_DELETE("it owns the elements that it has so far");
    void operator=(const Partial&) = IB_DECL_DELETE("it owns the elements that it has so far");

public:
    auto len() const -> usize { return m_len; }

    void push([[maybe_unused]] T val)
    {
        ib::assert_(m_len < N, "array::Partial::push: the array of {} is complete", N);
        if constexpr (N != 0)
        {
            new (&m_buf[m_len]) T(mem::move(val));
            m_len += 1;
        }
    }

    auto finish() -> Array<T, N>
    {
        ib::assert_(m_len == N, "array::Partial::finish: {} of {} elements", m_len, N);
        if constexpr (N == 0)
        {
            return Array<T, N>{};
        }
        else
        {
            return detail::with_indices<N>([&]<usize... I>() { return Array<T, N>{{mem::move(m_buf[I])...}}; });
        }
    }
};

/// `Option<T>` and `Result<T, E>`: what they have, and the same type for another value
template <typename R>
struct Try;

template <typename T>
struct Try<Option<T>>
{
    using Value = T;
    template <typename U>
    using With = Option<U>;

    static auto has_value(const Option<T>& x) -> bool { return x.is_some(); }

    template <typename U>
    static auto rethrow(Option<T>&) -> Option<U>
    {
        return {};
    }
};

template <typename T, typename E>
struct Try<Result<T, E>>
{
    using Value = T;
    template <typename U>
    using With = Result<U, E>;

    static auto has_value(const Result<T, E>& x) -> bool { return x.is_ok(); }

    template <typename U>
    static auto rethrow(Result<T, E>& x) -> Result<U, E>
    {
        return x.unwrap_err_unchecked();
    }
};

}  // namespace detail

/// the elements of an array by value
template <typename T, usize N>
struct IntoIter;

/// `N` elements of type `T`, in the object itself
template <typename T, usize N>
struct Array
{
    using Item = T;
    static constexpr usize LEN = N;

    // public, for the initialization with braces: `Array<i32, 3>{1, 2, 3}`.
    // without them, the elements of a trivial `T` are not initialized
    typename detail::Storage<T, N>::Type m_data;

public:
    /// the elements are `f(0)`, `f(1)`, ..
    static constexpr auto from_fn(auto&& f) -> Array
    {
        return detail::with_indices<N>([&]<usize... I>() { return Array{{f(I)...}}; });
    }

    /// every element is a clone of `val`
    static constexpr auto repeat([[maybe_unused]] const T& val) -> Array
    {
        return Array::from_fn([&](usize) -> T { return mem::clone(val); });
    }

    /// clones the elements of a slice, none if its length is not `N`
    static constexpr auto try_from(Slice<const T> s) -> Option<Array>
    {
        if (s.len() != N)
        {
            return {};
        }
        return Array::from_fn([&](usize i) -> T { return mem::clone(s.as_ptr()[i]); });
    }

    /// the first `N` elements of an iterator, none if it has fewer
    static auto from_iter(auto&& iter) -> Option<Array>
    {
        auto res = detail::Partial<T, N>{};
        while (res.len() < N)
        {
            auto x = iter.next();
            if (!x)
            {
                return {};
            }
            res.push(x.unwrap_unchecked());
        }
        return res.finish();
    }

public:
    static constexpr auto len() -> usize { return N; }

    static constexpr auto is_empty() -> bool { return N == 0; }

    constexpr auto as_ptr() const IB_LIFETIMEBOUND -> const T*
    {
        if constexpr (N == 0)
        {
            return nullptr;
        }
        else
        {
            return m_data;
        }
    }

    constexpr auto as_mut_ptr() IB_LIFETIMEBOUND -> T*
    {
        if constexpr (N == 0)
        {
            return nullptr;
        }
        else
        {
            return m_data;
        }
    }

    constexpr auto as_slice() const IB_LIFETIMEBOUND -> Slice<const T> { return {this->as_ptr(), N}; }

    constexpr auto as_mut_slice() IB_LIFETIMEBOUND -> Slice<T> { return {this->as_mut_ptr(), N}; }

    constexpr operator Slice<const T>() const IB_LIFETIMEBOUND { return this->as_slice(); }

    constexpr operator Slice<T>() IB_LIFETIMEBOUND { return this->as_mut_slice(); }

    /// pointers to the elements
    constexpr auto each_ref() const IB_LIFETIMEBOUND -> Array<const T*, N>
    {
        return Array<const T*, N>::from_fn([&](usize i) { return this->as_ptr() + i; });
    }

    constexpr auto each_mut() IB_LIFETIMEBOUND -> Array<T*, N>
    {
        return Array<T*, N>::from_fn([&](usize i) { return this->as_mut_ptr() + i; });
    }

public:
    /// not checked
    constexpr auto operator[](usize idx) const IB_LIFETIMEBOUND->const T& { return this->as_ptr()[idx]; }

    /// not checked
    constexpr auto operator[](usize idx) IB_LIFETIMEBOUND->T& { return this->as_mut_ptr()[idx]; }

    auto operator[](Range ids) const IB_LIFETIMEBOUND->Slice<const T> { return this->as_slice()[ids]; }

    auto operator[](Range ids) IB_LIFETIMEBOUND->Slice<T> { return this->as_mut_slice()[ids]; }

    /// none if `idx` is out of range
    constexpr auto get(usize idx) const IB_LIFETIMEBOUND -> Option<const T&>
    {
        return idx < N ? Option<const T&>{this->as_ptr()[idx]} : Option<const T&>{};
    }

    constexpr auto get_mut(usize idx) IB_LIFETIMEBOUND -> Option<T&>
    {
        return idx < N ? Option<T&>{this->as_mut_ptr()[idx]} : Option<T&>{};
    }

    /// `get`, or `get_mut` of an array that is not const
    constexpr auto at(usize idx) const IB_LIFETIMEBOUND -> Option<const T&> { return this->get(idx); }

    constexpr auto at(usize idx) IB_LIFETIMEBOUND -> Option<T&> { return this->get_mut(idx); }

    constexpr auto first() const IB_LIFETIMEBOUND -> Option<const T&> { return this->get(0); }

    constexpr auto first_mut() IB_LIFETIMEBOUND -> Option<T&> { return this->get_mut(0); }

    // the index wraps if there are no elements, and is out of range
    constexpr auto last() const IB_LIFETIMEBOUND -> Option<const T&> { return this->get(N - 1); }

    constexpr auto last_mut() IB_LIFETIMEBOUND -> Option<T&> { return this->get_mut(N - 1); }

public:
    /// the first element and the others
    auto split_first() const IB_LIFETIMEBOUND -> Option<Tuple<const T&, Slice<const T>>>
    {
        if constexpr (N == 0)
        {
            return {};
        }
        else
        {
            return Tuple<const T&, Slice<const T>>{m_data[0], Slice<const T>{m_data + 1, N - 1}};
        }
    }

    auto split_first_mut() IB_LIFETIMEBOUND -> Option<Tuple<T&, Slice<T>>>
    {
        if constexpr (N == 0)
        {
            return {};
        }
        else
        {
            return Tuple<T&, Slice<T>>{m_data[0], Slice<T>{m_data + 1, N - 1}};
        }
    }

    /// the last element and the others
    auto split_last() const IB_LIFETIMEBOUND -> Option<Tuple<const T&, Slice<const T>>>
    {
        if constexpr (N == 0)
        {
            return {};
        }
        else
        {
            return Tuple<const T&, Slice<const T>>{m_data[N - 1], Slice<const T>{m_data, N - 1}};
        }
    }

    auto split_last_mut() IB_LIFETIMEBOUND -> Option<Tuple<T&, Slice<T>>>
    {
        if constexpr (N == 0)
        {
            return {};
        }
        else
        {
            return Tuple<T&, Slice<T>>{m_data[N - 1], Slice<T>{m_data, N - 1}};
        }
    }

    /// like the one of `Slice`, `mid` is clamped
    auto split_at(usize mid) const IB_LIFETIMEBOUND -> Tuple<Slice<const T>, Slice<const T>>
    {
        return this->as_slice().split_at(mid);
    }

    auto split_at_mut(usize mid) IB_LIFETIMEBOUND -> Tuple<Slice<T>, Slice<T>>
    {
        return this->as_mut_slice().split_at_mut(mid);
    }

    /// the first `M` elements and the others, as arrays
    template <usize M>
    auto split_array_ref() const IB_LIFETIMEBOUND -> Tuple<const Array<T, M>&, const Array<T, N - M>&>
    {
        static_assert(M <= N, "Array::split_array_ref: out of range");
        return {Array::view<M>(this->as_ptr()), Array::view<N - M>(this->as_ptr() + M)};
    }

    template <usize M>
    auto split_array_mut() IB_LIFETIMEBOUND -> Tuple<Array<T, M>&, Array<T, N - M>&>
    {
        static_assert(M <= N, "Array::split_array_mut: out of range");
        return {Array::view<M>(this->as_mut_ptr()), Array::view<N - M>(this->as_mut_ptr() + M)};
    }

    /// the last `M` elements and the ones before them, as arrays
    template <usize M>
    auto rsplit_array_ref() const IB_LIFETIMEBOUND -> Tuple<const Array<T, N - M>&, const Array<T, M>&>
    {
        return this->template split_array_ref<N - M>();
    }

    template <usize M>
    auto rsplit_array_mut() IB_LIFETIMEBOUND -> Tuple<Array<T, N - M>&, Array<T, M>&>
    {
        return this->template split_array_mut<N - M>();
    }

    /// arrays of `M` elements, and the elements after the last one
    template <usize M>
    auto as_chunks() const IB_LIFETIMEBOUND -> Tuple<Slice<const Array<T, M>>, Slice<const T>>
    {
        static_assert(M != 0, "Array::as_chunks: a chunk has elements");
        const auto p = this->as_ptr();
        return {Array::chunks_at<M>(p), Slice<const T>{p + N / M * M, N % M}};
    }

    template <usize M>
    auto as_chunks_mut() IB_LIFETIMEBOUND -> Tuple<Slice<Array<T, M>>, Slice<T>>
    {
        static_assert(M != 0, "Array::as_chunks_mut: a chunk has elements");
        const auto p = this->as_mut_ptr();
        return {Array::chunks_at<M>(p), Slice<T>{p + N / M * M, N % M}};
    }

    /// the elements before the first array, and arrays of `M` elements up to the end
    template <usize M>
    auto as_rchunks() const IB_LIFETIMEBOUND -> Tuple<Slice<const T>, Slice<const Array<T, M>>>
    {
        static_assert(M != 0, "Array::as_rchunks: a chunk has elements");
        const auto p = this->as_ptr();
        return {Slice<const T>{p, N % M}, Array::chunks_at<M>(p + N % M)};
    }

    template <usize M>
    auto as_rchunks_mut() IB_LIFETIMEBOUND -> Tuple<Slice<T>, Slice<Array<T, M>>>
    {
        static_assert(M != 0, "Array::as_rchunks_mut: a chunk has elements");
        const auto p = this->as_mut_ptr();
        return {Slice<T>{p, N % M}, Array::chunks_at<M>(p + N % M)};
    }

    auto chunks(usize n) const IB_LIFETIMEBOUND -> slice::Chunks<const T> { return this->as_slice().chunks(n); }

    auto windows(usize n) const IB_LIFETIMEBOUND -> slice::Windows<const T> { return this->as_slice().windows(n); }

public:
    // the asserts are not constexpr, so they are only called if they fail
    constexpr void swap(usize i, usize j)
    {
        if (!(i < N && j < N))
        {
            ib::assert_(false, "Array::swap: i(={}), j(={}) out of range(={})", i, j, N);
        }
        if (i != j)
        {
            Array::swap_at(this->as_mut_ptr() + i, this->as_mut_ptr() + j);
        }
    }

    /// swaps the elements with the ones of another array
    constexpr void swap(Array& other)
    {
        for (auto i = usize{0}; i < N; ++i)
        {
            Array::swap_at(this->as_mut_ptr() + i, other.as_mut_ptr() + i);
        }
    }

    constexpr void swap_with_slice(Slice<T> other)
    {
        if (!(other.len() == N))
        {
            ib::assert_(false, "Array::swap_with_slice: self.len(={}) != other.len(={})", N, other.len());
        }
        for (auto i = usize{0}; i < N; ++i)
        {
            Array::swap_at(this->as_mut_ptr() + i, other.as_mut_ptr() + i);
        }
    }

    constexpr void reverse() { this->reverse_range(0, N); }

    /// the first `mid` elements move to the end
    constexpr void rotate_left(usize mid)
    {
        if (!(mid <= N))
        {
            ib::assert_(false, "Array::rotate_left: mid(={}) out of range(={})", mid, N);
        }
        this->reverse_range(0, mid);
        this->reverse_range(mid, N);
        this->reverse_range(0, N);
    }

    /// the last `k` elements move to the front
    constexpr void rotate_right(usize k)
    {
        if (!(k <= N))
        {
            ib::assert_(false, "Array::rotate_right: k(={}) out of range(={})", k, N);
        }
        this->rotate_left(N - k);
    }

    /// every element becomes a clone of `val`
    constexpr void fill([[maybe_unused]] const T& val)
    {
        for (auto i = usize{0}; i < N; ++i)
        {
            (*this)[i] = mem::clone(val);
        }
    }

    constexpr auto contains(const T& val) const -> bool
    {
        for (auto i = usize{0}; i < N; ++i)
        {
            if ((*this)[i] == val)
            {
                return true;
            }
        }
        return false;
    }

    auto starts_with(Slice<const T> needle) const -> bool { return this->as_slice().starts_with(needle); }

    auto ends_with(Slice<const T> needle) const -> bool { return this->as_slice().ends_with(needle); }

public:
    auto iter() const IB_LIFETIMEBOUND -> slice::Iter<const T> { return {this->as_ptr(), N}; }

    auto iter_mut() IB_LIFETIMEBOUND -> slice::Iter<T> { return {this->as_mut_ptr(), N}; }

    /// moves the elements out
    auto into_iter() && -> IntoIter<T, N> { return IntoIter<T, N>{{}, mem::move(*this)}; }

    constexpr void for_each(this auto&& self, auto&& f)
    {
        for (auto i = usize{0}; i < N; ++i)
        {
            f(static_cast<decltype(self)&&>(self)[i]);
        }
    }

    /// an array of `f(x)` for every element. the elements of an rvalue are moved into `f`
    template <typename F, typename U = FnOut<F&, const T&>>
    constexpr auto map(F&& f) const& -> Array<U, N>
    {
        return Array<U, N>::from_fn([&](usize i) -> U { return f((*this)[i]); });
    }

    template <typename F, typename U = FnOut<F&, T>>
    constexpr auto map(F&& f) && -> Array<U, N>
    {
        return Array<U, N>::from_fn([&](usize i) -> U { return f(static_cast<T&&>((*this)[i])); });
    }

    /// like `map`, for an `f` that returns an `Option` or a `Result`: the first one without a value is the result
    template <typename F, typename R = FnOut<F&, const T&>>
    auto try_map(F&& f) const& -> detail::Try<R>::template With<Array<typename detail::Try<R>::Value, N>>
    {
        return Array::template try_collect<R>([&](usize i) -> R { return f((*this)[i]); });
    }

    template <typename F, typename R = FnOut<F&, T>>
    auto try_map(F&& f) && -> detail::Try<R>::template With<Array<typename detail::Try<R>::Value, N>>
    {
        return Array::template try_collect<R>([&](usize i) -> R { return f(static_cast<T&&>((*this)[i])); });
    }

    /// pairs of the elements of two arrays
    template <typename U>
    constexpr auto zip(Array<U, N> other) && -> Array<Tuple<T, U>, N>
    {
        return Array<Tuple<T, U>, N>::from_fn(
            [&](usize i) { return Tuple<T, U>{static_cast<T&&>((*this)[i]), static_cast<U&&>(other[i])}; });
    }

    template <typename U>
    constexpr auto zip(Array<U, N> other) const& -> Array<Tuple<T, U>, N>
    {
        return Array<Tuple<T, U>, N>::from_fn(
            [&](usize i) { return Tuple<T, U>{mem::clone((*this)[i]), static_cast<U&&>(other[i])}; });
    }

    /// calls `f` with 0, 1, .. until it returns an `Option` or a `Result` without a value
    template <typename R>
    static auto try_collect(auto&& f) -> detail::Try<R>::template With<Array<typename detail::Try<R>::Value, N>>
    {
        using Out = Array<typename detail::Try<R>::Value, N>;
        auto res = detail::Partial<typename detail::Try<R>::Value, N>{};
        for (auto i = usize{0}; i < N; ++i)
        {
            R x = f(i);
            if (!detail::Try<R>::has_value(x))
            {
                return detail::Try<R>::template rethrow<Out>(x);
            }
            res.push(x.unwrap_unchecked());
        }
        return res.finish();
    }

public:
    // trait: Clone
    constexpr auto clone() const -> Array
        requires(mem::clone_<T>)
    {
        return Array::from_fn([&](usize i) -> T { return mem::clone((*this)[i]); });
    }

    // trait: Hash, with the length like in Rust
    void hash(auto& state) const
    {
        state.write_any(N);
        this->for_each([&](const T& x) { state.write_any(x); });
    }

    // trait: fmt::Display
    void fmt(auto& f) const { this->as_slice().fmt(f); }

    // trait: serde::Serialize. `serde::detail::deserialize_builtin` reads it
    void serialize(auto& ser) const { this->as_slice().serialize(ser); }

    // trait: ops::Eq
    template <typename U>
    constexpr auto operator==(const Array<U, N>& other) const -> bool
    {
        for (auto i = usize{0}; i < N; ++i)
        {
            if (!((*this)[i] == other[i]))
            {
                return false;
            }
        }
        return true;
    }

    auto operator==(Slice<const T> other) const -> bool { return this->as_slice() == other; }

    // trait: ops::Ord, lexicographic
    template <typename U>
    constexpr auto operator<=>(const Array<U, N>& other) const -> cmp::Order
        requires(cmp::order_<T, U>)
    {
        for (auto i = usize{0}; i < N; ++i)
        {
            const auto res = cmp::compare((*this)[i], other[i]);
            if (res != 0)
            {
                return res;
            }
        }
        return 0;
    }

    // trait: ranged-for
    friend constexpr auto begin(const Array& self IB_LIFETIMEBOUND) -> const T* { return self.as_ptr(); }

    // trait: ranged-for
    friend constexpr auto end(const Array& self IB_LIFETIMEBOUND) -> const T* { return self.as_ptr() + N; }

    // trait: ranged-for
    friend constexpr auto begin(Array& self IB_LIFETIMEBOUND) -> T* { return self.as_mut_ptr(); }

    // trait: ranged-for
    friend constexpr auto end(Array& self IB_LIFETIMEBOUND) -> T* { return self.as_mut_ptr() + N; }

private:
    template <usize M>
    static auto view(const T* p) -> const Array<T, M>&
    {
        return *reinterpret_cast<const Array<T, M>*>(p);
    }

    template <usize M>
    static auto view(T* p) -> Array<T, M>&
    {
        return *reinterpret_cast<Array<T, M>*>(p);
    }

    template <usize M>
    static auto chunks_at(const T* p) -> Slice<const Array<T, M>>
    {
        return {reinterpret_cast<const Array<T, M>*>(p), N / M};
    }

    template <usize M>
    static auto chunks_at(T* p) -> Slice<Array<T, M>>
    {
        return {reinterpret_cast<Array<T, M>*>(p), N / M};
    }

    static constexpr void swap_at(T* a, T* b)
    {
        // `mem::swap` is not constexpr
        if consteval
        {
            auto tmp = static_cast<T&&>(*a);
            *a = static_cast<T&&>(*b);
            *b = static_cast<T&&>(tmp);
        }
        else
        {
            mem::swap(*a, *b);
        }
    }

    constexpr void reverse_range(usize start, usize end)
    {
        while (start + 1 < end)
        {
            end -= 1;
            Array::swap_at(this->as_mut_ptr() + start, this->as_mut_ptr() + end);
            start += 1;
        }
    }
};

template <typename T, typename... U>
Array(T, U...) -> Array<T, 1 + sizeof...(U)>;

template <typename T, usize N>
struct IntoIter : iter::DoubleEndedIterator<T>
{
    using Item = T;
    Array<T, N> m_data;
    usize m_start = 0;
    usize m_end = N;

public:
    auto len() const -> usize { return m_end - m_start; }

    auto as_slice() const IB_LIFETIMEBOUND -> Slice<const T> { return m_data[Range{m_start, m_end}]; }

    auto next() -> Option<T>
    {
        if (m_start == m_end)
        {
            return {};
        }
        return mem::move(m_data[m_start++]);
    }

    auto next_back() -> Option<T>
    {
        if (m_start == m_end)
        {
            return {};
        }
        return mem::move(m_data[--m_end]);
    }

    // the one of `Iterator` passes lvalues, which do not become a parameter by value of a type that only moves
    void for_each(this auto self, auto&& f)
    {
        while (self.m_start != self.m_end)
        {
            f(mem::move(self.m_data[self.m_start++]));
        }
    }
};

/// an array of `f(0)`, `f(1)`, ..
template <usize N, typename F>
constexpr auto from_fn(F&& f) -> Array<FnOut<F&, usize>, N>
{
    return Array<FnOut<F&, usize>, N>::from_fn(f);
}

/// like `from_fn`, for an `f` that returns an `Option` or a `Result`: the first one without a value is the result
template <usize N, typename F, typename R = FnOut<F&, usize>>
auto try_from_fn(F&& f) -> detail::Try<R>::template With<Array<typename detail::Try<R>::Value, N>>
{
    return Array<typename detail::Try<R>::Value, N>::template try_collect<R>(f);
}

/// an array of clones of `val`
template <usize N, typename T>
constexpr auto repeat(const T& val) -> Array<T, N>
{
    return Array<T, N>::repeat(val);
}

/// a value as an array of one element, without a copy
template <typename T>
auto from_ref(const T& val IB_LIFETIMEBOUND) -> const Array<T, 1>&
{
    return *reinterpret_cast<const Array<T, 1>*>(&val);
}

template <typename T>
auto from_mut(T& val IB_LIFETIMEBOUND) -> Array<T, 1>&
{
    return *reinterpret_cast<Array<T, 1>*>(&val);
}

}  // namespace ib::array

namespace ib
{
using array::Array;
}  // namespace ib
