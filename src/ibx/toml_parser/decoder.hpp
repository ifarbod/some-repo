// Copyright (c) Individual contributors to toml-rs
// SPDX-License-Identifier: MIT OR Apache-2.0
//
// SPDX-FileCopyrightText: 2026 iFarbod
// Modified: ported from toml-rs' crates/toml_parser/src/decoder/mod.rs to the ib standard library (no STL).
// See docs/THIRD_PARTY.md.

#pragma once

#include "toml_parser/error.hpp"

namespace ib::toml_parser
{

/// how a key or a string is written. a bare key and any other scalar have none
enum class Encoding : u8
{
    LiteralString = '\'',
    BasicString = '"',
    MlLiteralString = 1,
    MlBasicString,
};

/// the name of the enumerator, for debugging
auto to_str(Encoding encoding) -> Str;
auto description(Encoding encoding) -> Str;

/// a borrowed string that becomes an owned one if it has to be changed, for decoding without needless allocations
class CowStr
{
    Str m_borrowed;
    String m_owned;
    bool m_is_owned = false;

public:
    CowStr() = default;

    explicit CowStr(Str s) : m_borrowed{s} {}

    explicit CowStr(String s) : m_owned{mem::move(s)}, m_is_owned{true} {}

    auto is_borrowed() const -> bool { return !m_is_owned; }

    auto as_str() const IB_LIFETIMEBOUND -> Str { return m_is_owned ? m_owned.as_str() : m_borrowed; }

    auto into_owned() && -> String { return m_is_owned ? mem::move(m_owned) : String::from(m_borrowed); }

    auto clone() const -> CowStr { return m_is_owned ? CowStr{m_owned.clone()} : CowStr{m_borrowed}; }

    // trait: StringBuilder
    void clear();
    auto push_str(Str s) -> bool;
    auto push_char(char32_t c) -> bool;

private:
    auto to_mut() -> String&;
};

/// receives a decoded string: a `Str` for one that does not have to be changed, a `CowStr`, a `String`, or `Ignore`.
///
/// the functions return false if there is no room, or for a `Str` if it cannot be a part of the source
struct StringBuilder
{
    struct Impl;

    struct Vtbl
    {
        void (*clear)(void*);
        bool (*push_str)(void*, Str);
        bool (*push_char)(void*, char32_t);
    };

    static void clear_impl(Str& x) { x = Str{x.ptr(), 0}; }

    static void clear_impl(auto& x) { x.clear(); }

    static auto push_str_impl(Str& x, Str s) -> bool
    {
        if (!x.is_empty())
        {
            return false;
        }
        x = s;
        return true;
    }

    static auto push_str_impl(String& x, Str s) -> bool
    {
        x.push_str(s);
        return true;
    }

    static auto push_str_impl(auto& x, Str s) -> bool { return x.push_str(s); }

    static auto push_char_impl(Str&, char32_t) -> bool { return false; }

    static auto push_char_impl(String& x, char32_t c) -> bool
    {
        x.push(c);
        return true;
    }

    static auto push_char_impl(auto& x, char32_t c) -> bool { return x.push_char(c); }

    template <typename X>
    static constexpr auto VTBL = Vtbl{
        .clear = [](void* x) { StringBuilder::clear_impl(*static_cast<X*>(x)); },
        .push_str = [](void* x, Str s) { return StringBuilder::push_str_impl(*static_cast<X*>(x), s); },
        .push_char = [](void* x, char32_t c) { return StringBuilder::push_char_impl(*static_cast<X*>(x), c); },
    };
};

struct StringBuilder::Impl
{
    const Vtbl* m_vtbl;
    void* m_impl;

public:
    void clear() { (m_vtbl->clear)(m_impl); }

    [[nodiscard]]
    auto push_str(Str s) -> bool
    {
        return (m_vtbl->push_str)(m_impl, s);
    }

    [[nodiscard]]
    auto push_char(char32_t c) -> bool
    {
        return (m_vtbl->push_char)(m_impl, c);
    }
};

namespace detail
{

/// a set of bytes, with a lookup table
struct ByteSet
{
    bool m_has[256] = {};

public:
    constexpr auto with(u8 lo, u8 hi) const -> ByteSet
    {
        auto res = *this;
        for (auto i = u32{lo}; i <= hi; ++i)
        {
            res.m_has[i] = true;
        }
        return res;
    }

    constexpr auto with(char c) const -> ByteSet { return this->with(u8(c), u8(c)); }

    constexpr auto contains(char c) const -> bool { return m_has[u8(c)]; }

    /// the number of leading bytes of `s` that are in the set
    constexpr auto prefix_len(Str s) const -> usize
    {
        auto i = usize{0};
        while (i < s.m_len && m_has[u8(s.m_ptr[i])])
        {
            ++i;
        }
        return i;
    }

    /// the number of leading bytes of `s` that are not in the set
    constexpr auto until_len(Str s) const -> usize
    {
        auto i = usize{0};
        while (i < s.m_len && !m_has[u8(s.m_ptr[i])])
        {
            ++i;
        }
        return i;
    }
};

constexpr auto WSCHAR = ByteSet{}.with(' ').with('\t');

constexpr Str ML_LITERAL_STRING_DELIM = "'''";
constexpr Str ML_BASIC_STRING_DELIM = "\"\"\"";

/// `s` without its first `n` bytes
constexpr auto skip(Str s, usize n) -> Str
{
    return Str{s.m_ptr + n, s.m_len - n};
}

/// splits the first `n` bytes off `s`
constexpr auto take(Str& s, usize n) -> Str
{
    const auto res = Str{s.m_ptr, n};
    s = detail::skip(s, n);
    return res;
}

/// where `part`, which is a part of `whole`, starts
inline auto offset_from(Str part, Str whole) -> usize
{
    return usize(part.m_ptr - whole.m_ptr);
}

inline auto starts_with(Str s, Str prefix) -> bool
{
    return s.m_len >= prefix.m_len && Str{s.m_ptr, prefix.m_len} == prefix;
}

inline auto ends_with(Str s, Str suffix) -> bool
{
    return s.m_len >= suffix.m_len && detail::skip(s, s.m_len - suffix.m_len) == suffix;
}

}  // namespace detail

}  // namespace ib::toml_parser
