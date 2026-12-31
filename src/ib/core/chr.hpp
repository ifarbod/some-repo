// SPDX-FileCopyrightText: 2026 iFarbod
//
// SPDX-License-Identifier: LicenseRef-Proprietary

#pragma once

#include "ib/core/iter.hpp"
#include "ib/core/option.hpp"
#include "ib/core/slice.hpp"

namespace ib::chr
{

constexpr char32_t INVALID = 0xFFFD;

struct IB_GSL_POINTER Chars : iter::Iterator<char32_t>
{
    Slice<const u8> m_buf;

public:
    auto next() -> Option<char32_t>;
    auto next_back() -> Option<char32_t>;
};

struct IB_GSL_POINTER U16Chars : iter::Iterator<char32_t>
{
    Slice<const u16> m_buf;

public:
    auto next() -> Option<char32_t>;
};

auto encode_utf8(Slice<u8> buf, char32_t ch) -> Slice<u8>;
auto decode_utf8(Slice<const u8> buf) -> Chars;

auto encode_utf16(Slice<u16> buf, char32_t ch) -> Slice<u16>;
auto decode_utf16(Slice<const u16> buf) -> U16Chars;

/// false for what Rust's `{:?}` writes as `\u{..}`: control and combining characters, separators other than a space,
/// and what is not assigned
auto is_printable(char32_t ch) -> bool;

constexpr auto is_number(char ch) -> bool
{
    return '0' <= ch && ch <= '9';
}

constexpr auto is_alpha(char ch) -> bool
{
    const auto lower = ch | 32;  // to lower
    return ('a' <= lower && lower <= 'z');
}

constexpr auto is_upcase(char ch) -> bool
{
    return 'A' <= ch && ch <= 'Z';
}

constexpr auto is_lowcase(char ch) -> bool
{
    return 'a' <= ch && ch <= 'z';
}

}  // namespace ib::chr
