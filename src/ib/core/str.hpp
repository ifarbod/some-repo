// SPDX-FileCopyrightText: 2026 iFarbod
//
// SPDX-License-Identifier: LicenseRef-Proprietary

#pragma once

#include "ib/core/chr.hpp"
#include "ib/core/slice.hpp"

namespace ib::str
{

using chr::Chars;
using slice::Range;

struct IB_GSL_POINTER Str
{
    const char* IB_NULLABLE m_ptr = nullptr;
    usize m_len = 0;

public:
    constexpr Str() = default;

    constexpr Str(const char* IB_NULLABLE s IB_LIFETIMEBOUND, usize n) : m_ptr{s}, m_len{n} {}

    constexpr Str(const char* IB_NULLABLE s IB_LIFETIMEBOUND) : m_ptr{s}, m_len{s == nullptr ? 0 : __builtin_strlen(s)}
    {
    }

    static constexpr auto from_utf8(Slice<const u8> s) -> Str
    {
        return Str{reinterpret_cast<const char*>(s.m_ptr), s.m_len};
    }

    static constexpr auto from_cstr(const char* IB_NULLABLE s) -> Str
    {
        const auto n = s ? __builtin_strlen(s) : 0;
        return Str{s, n};
    }

public:
    constexpr auto ptr() const -> const char* IB_NULLABLE { return m_ptr; }

    constexpr auto len() const -> usize { return m_len; }

    constexpr auto as_ptr() const -> const char* IB_NULLABLE { return m_ptr; }

    constexpr auto as_str() const -> Str { return *this; }

    constexpr auto data() const -> const char* IB_NULLABLE { return m_ptr; }

    constexpr auto size() const -> usize { return m_len; }

    constexpr auto is_empty() const -> bool { return m_len == 0; }

    // MSVC LTCG reports C4702 here when this is inlined next to a noreturn path
    IB_WARNING_DISABLE_MSVC_PUSH(4702)
    constexpr auto as_bytes() const -> Slice<const u8> { return {ptr::cast<const u8>(m_ptr), m_len}; }
    IB_WARNING_DISABLE_MSVC_POP

public:
    constexpr auto operator[](usize idx) const -> char
    {
        if (!m_ptr || idx >= m_len)
        {
            return 0;
        }
        return m_ptr[idx];
    }

    constexpr auto operator[](Range ids) const -> Str
    {
        ids = ids.wrap(m_len);
        return Str{m_ptr + ids.m_start, ids.len()};
    }

    auto split_at(usize mid) const -> Tuple<Str, Str>
    {
        const auto x = mid < m_len ? mid : m_len;
        return Tuple{Str{m_ptr, x}, Str{m_ptr + x, m_len - x}};
    }

public:
    constexpr auto operator==(Str other) const -> bool { return this->eq(other); }

    constexpr auto operator<=>(Str other) const -> i32 { return this->cmp(other); }

    constexpr auto eq(Str s) const -> bool
    {
        if (m_len != s.m_len)
        {
            return false;
        }
        if (m_len == 0 || m_ptr == s.m_ptr)
        {
            return true;
        }
        return __builtin_memcmp(m_ptr, s.m_ptr, m_len) == 0;
    }

    constexpr auto cmp(Str other) const -> i32
    {
        const auto min_len = m_len < other.m_len ? m_len : other.m_len;
        if (min_len != 0)
        {
            const auto ret = __builtin_memcmp(m_ptr, other.m_ptr, min_len);
            if (ret != 0)
            {
                return ret < 0 ? -1 : 1;
            }
        }
        return m_len == other.m_len ? 0 : (m_len < other.m_len ? -1 : 1);
    }

    using Iter = slice::Iter<const char>;
    auto iter() const -> slice::Iter<const char> { return Iter{m_ptr, m_len}; }

    auto chars() const -> Chars { return Chars{{}, this->as_bytes()}; }

public:
    auto find(auto&& pat) const -> Option<usize>;
    auto rfind(auto&& pat) const -> Option<usize>;

    auto contains(auto&& pat) const -> bool;
    auto starts_with(auto&& pat) const -> bool;
    auto ends_with(auto&& pat) const -> bool;

    auto trim_start() const -> Str;
    auto trim_start_matches(auto&& pat) const -> Str;

    auto trim_end() const -> Str;
    auto trim_end_matches(auto&& pat) const -> Str;

    auto trim() const -> Str;
    auto trim_matches(auto&& pat) const -> Str;

    auto split_once(auto&& pat) const -> Option<Tuple<Str, Str>>;
    auto rsplit_once(auto&& pat) const -> Option<Tuple<Str, Str>>;

public:
    // trait: fmt::Display
    void fmt(fmt::Formatter& f) const;

    // trait: str::FromStr
    template <typename T>
    auto parse() const -> Option<T>;

    // trait: serde::Serialize
    void serialize(auto& ser) const { ser.serialize_str(*this); }

    // trait: hash::Hash
    void hash(auto& state) const { state.write(this->as_bytes()); }
};

struct AsStr
{
    static auto as_str(const auto& self) -> Str
    {
        if constexpr (requires { Str{self}; })
        {
            return Str{self};
        }
        else
        {
            return self.as_str();
        }
    }
};

template <typename T>
struct FromStr
{
    static auto from_str(Str) -> Option<T>;
};

/// where a byte string stops being UTF-8
struct Utf8Error
{
    /// the length of the valid part in front of the error
    usize valid_up_to = 0;
    /// the length of the invalid sequence. 0 if the input ends within a character
    u8 error_len = 0;

public:
    // trait: fmt::Display
    void fmt(fmt::Formatter& f) const;
};

/// none if `s` is UTF-8. overlong forms, surrogates and values above U+10FFFF are not
auto validate_utf8(Slice<const u8> s) -> Option<Utf8Error>;

/// parses digits with a sign in front of them, but without a prefix like `0x`. `radix` is at most 16.
/// none if there is anything else, or if the value is out of range
auto from_str_radix(Str s, u32 radix) -> Option<i64>;

template <typename T>
auto Str::parse() const -> Option<T>
{
    if constexpr (requires { T::from_str(*this); })
    {
        return T::from_str(*this);
    }
    else
    {
        return FromStr<T>::from_str(*this);
    }
}

struct SearchStep
{
    enum Kind
    {
        Done = 0,
        Match = 1,
        Reject = 2
    };
    Kind kind;
    Range range{0, 0};
};

struct Searcher
{
    auto next_match(this auto& self) -> SearchStep
    {
        while (true)
        {
            const auto step = self.next();
            switch (step.kind)
            {
                case SearchStep::Done:
                    return {SearchStep::Done};
                case SearchStep::Match:
                    return step;
                default:
                    break;
            }
        }
    }

    auto next_reject(this auto& self) -> SearchStep
    {
        while (true)
        {
            const auto step = self.next();
            switch (step.kind)
            {
                case SearchStep::Done:
                    return {SearchStep::Done};
                case SearchStep::Reject:
                    return step;
                default:
                    break;
            }
        }
    }

    auto next_match_back(this auto& self) -> SearchStep
    {
        while (true)
        {
            const auto step = self.next_back();
            switch (step.kind)
            {
                case SearchStep::Done:
                    return {SearchStep::Done};
                case SearchStep::Match:
                    return step;
                default:
                    break;
            }
        }
    }

    auto next_reject_back(this auto& self) -> SearchStep
    {
        while (true)
        {
            const auto step = self.next_back();
            switch (step.kind)
            {
                case SearchStep::Done:
                    return {SearchStep::Done};
                case SearchStep::Reject:
                    return step;
                default:
                    break;
            }
        }
    }
};

class IB_GSL_POINTER CharSearcher : public Searcher
{
    Str m_haystack;
    char m_needle;
    usize m_finger = 0;
    usize m_finger_back = m_haystack.m_len;

public:
    CharSearcher(Str haystack IB_LIFETIMEBOUND, char needle) : m_haystack{haystack}, m_needle{needle} {}

    auto next() -> SearchStep;
    auto next_back() -> SearchStep;
};

class IB_GSL_POINTER StrSearcher : public Searcher
{
    Str m_haystack;
    Str m_needle;
    usize m_finger = 0;
    usize m_finger_back = m_haystack.m_len;

public:
    StrSearcher(Str haystack IB_LIFETIMEBOUND, Str needle IB_LIFETIMEBOUND) : m_haystack{haystack}, m_needle{needle} {}

    auto next() -> SearchStep;
    auto next_back() -> SearchStep;
};

class IB_GSL_POINTER CharPredicateSearcher : public Searcher
{
    using Pred = ops::Fn<bool(char)>;
    Str m_haystack;
    Pred m_pred;
    usize m_finger = 0;
    usize m_finger_back = m_haystack.m_len;

public:
    CharPredicateSearcher(Str haystack IB_LIFETIMEBOUND, auto& pred) : m_haystack{haystack}, m_pred{Pred{pred}} {}
    auto next() -> SearchStep;
    auto next_back() -> SearchStep;
};

struct Pattern
{
    static auto into_searcher(auto&& self, Str haystack)
    {
        if constexpr (requires { char{self}; })
        {
            return CharSearcher{haystack, self};
        }
        else if constexpr (requires { Str{self}; })
        {
            return StrSearcher{haystack, self};
        }
        else if constexpr (requires { self(char{0}); })
        {
            return CharPredicateSearcher{haystack, self};
        }
    }
};

auto Str::find(auto&& pat) const -> Option<usize>
{
    if (m_len == 0)
    {
        return {};
    }

    auto s = Pattern::into_searcher(pat, *this);
    const auto [kind, step] = s.next_match();
    if (kind != SearchStep::Match)
    {
        return {};
    }
    return step.m_start;
}

auto Str::rfind(auto&& pat) const -> Option<usize>
{
    if (m_len == 0)
    {
        return {};
    }

    auto s = Pattern::into_searcher(pat, *this);
    const auto [kind, step] = s.next_match_back();
    if (kind != SearchStep::Match)
    {
        return {};
    }
    return step.m_start;
}

auto Str::contains(auto&& pat) const -> bool
{
    if (m_len == 0)
    {
        return false;
    }

    auto s = Pattern::into_searcher(pat, *this);
    const auto [kind, step] = s.next_match();
    return kind == SearchStep::Match;
}

auto Str::starts_with(auto&& pat) const -> bool
{
    if (m_len == 0)
    {
        return false;
    }

    auto ss = Pattern::into_searcher(pat, *this);
    const auto step = ss.next();
    return step.kind == SearchStep::Match;
}

auto Str::ends_with(auto&& pat) const -> bool
{
    if (m_len == 0)
    {
        return false;
    }

    auto searcher = Pattern::into_searcher(pat, *this);
    const auto step = searcher.next_back();
    return step.kind == SearchStep::Match;
}

auto Str::trim_start_matches(auto&& pat) const -> Str
{
    if (m_len == 0)
    {
        return {};
    }

    auto s = Pattern::into_searcher(pat, *this);
    auto i = m_len;
    if (auto [kind, step] = s.next_reject(); kind != SearchStep::Done)
    {
        i = step.m_start;
    }
    return Str{m_ptr + i, m_len - i};
}

auto Str::trim_end_matches(auto&& pat) const -> Str
{
    if (m_len == 0)
    {
        return {};
    }

    auto s = Pattern::into_searcher(pat, *this);
    auto j = usize{0U};
    if (auto [kind, step] = s.next_reject_back(); kind != SearchStep::Done)
    {
        j = step.m_end;
    }
    return Str{m_ptr, j};
}

auto Str::trim_matches(auto&& pat) const -> Str
{
    if (m_len == 0)
    {
        return {};
    }

    auto s = Pattern::into_searcher(pat, *this);
    auto i = usize{0U};
    auto j = usize{0U};
    if (auto [kind, step] = s.next_reject(); kind != SearchStep::Done)
    {
        i = step.m_start;
        j = step.m_end;
    }
    if (auto [kind, step] = s.next_reject_back(); kind != SearchStep::Done)
    {
        j = step.m_end;
    }
    return Str{m_ptr + i, j - i};
}

auto Str::split_once(auto&& pat) const -> Option<Tuple<Str, Str>>
{
    if (m_len == 0)
    {
        return {};
    }

    auto s = Pattern::into_searcher(pat, *this);
    const auto [kind, range] = s.next_match();
    if (kind != SearchStep::Match)
    {
        return {};
    }
    const auto [i, j] = range;
    return Tuple{Str{m_ptr, i}, Str{m_ptr + j, m_len - j}};
}

auto Str::rsplit_once(auto&& pat) const -> Option<Tuple<Str, Str>>
{
    if (m_len == 0)
    {
        return {};
    }

    auto s = Pattern::into_searcher(pat, *this);
    auto [kind, step] = s.next_match_back();
    if (kind != SearchStep::Match)
    {
        return {};
    }
    const auto [i, j] = step;
    return Tuple{Str{m_ptr, i}, Str{m_ptr + j, m_len - j}};
}

}  // namespace ib::str

namespace ib
{
using str::Str;
}  // namespace ib
