// SPDX-FileCopyrightText: 2026 iFarbod
//
// SPDX-License-Identifier: LicenseRef-Proprietary

#include "ib/test/test.hpp"

namespace ib::chr::test
{

IB_TEST(encode_utf8)
{
    u8 buf[4] = {};
    auto encode = [&](char32_t c)
    {
        const auto v = chr::encode_utf8(buf, c);
        return Str::from_utf8(v);
    };

    // 1-byte: ASCII
    ib::assert_eq(encode(U'A'), Str{"A"});

    ib::assert_eq(encode(0x7F), Str{"\x7F"});

    // 2-byte: U+00E9 (é)
    ib::assert_eq(encode(U'é'), Str{"\xC3\xA9"});

    // 2-byte: boundary U+0080
    ib::assert_eq(encode(0x80), Str{"\xC2\x80"});

    // 2-byte: boundary U+07FF
    ib::assert_eq(encode(0x07FF), Str{"\xDF\xBF"});

    // 3-byte: U+4E2D (中)
    ib::assert_eq(encode(0x4E2D), Str{"\xE4\xB8\xAD"});

    // 3-byte: boundary U+0800
    ib::assert_eq(encode(0x800), Str{"\xE0\xA0\x80"});

    // 3-byte: boundary U+FFFF
    ib::assert_eq(encode(0xFFFF), Str{"\xEF\xBF\xBF"});

    // 4-byte: U+1F600 (😀)
    ib::assert_eq(encode(0x1F600), Str{"\xF0\x9F\x98\x80"});

    // 4-byte: boundary U+10000
    ib::assert_eq(encode(0x10000), Str{"\xF0\x90\x80\x80"});

    // 4-byte: boundary U+10FFFF
    ib::assert_eq(encode(0x10FFFF), Str{"\xF4\x8F\xBF\xBF"});

    // Invalid: above U+10FFFF
    ib::assert_eq(encode(0x110000), Str{});
}

IB_TEST(decode_utf8)
{
    auto decode = [](Str s)
    {
        auto chars = s.chars();
        return chars.next().unwrap_or(chr::INVALID);
    };

    // 1-byte
    ib::assert_eq(decode("A"), char32_t{'A'});

    // 2-byte: é (0xC3 0xA9)
    ib::assert_eq(decode("é"), char32_t{U'é'});

    // 3-byte: 中 (0xE4 0xB8 0xAD)
    ib::assert_eq(decode("中"), char32_t{U'中'});

    // 4-byte: 😀 (0xF0 0x9F 0x98 0x80)
    ib::assert_eq(decode("😀"), char32_t{0x1F600});

    // Invalid n=0
    ib::assert_eq(decode(""), chr::INVALID);
}

IB_TEST(encode_utf16)
{
    u16 buf[3] = {0, 0, 0};
    auto encode = [&](char32_t ch) -> Slice<const char16_t>
    {
        const auto ws = chr::encode_utf16(buf, ch);
        if (ws.is_empty())
        {
            return {};
        }
        return Slice{ptr::cast<const char16_t>(ws.m_ptr), ws.m_len + 1};
    };

    // BMP
    ib::assert_eq(encode(U'A'), Slice{u"\u0041"});
    ib::assert_eq(encode(U'中'), Slice{u"\u4E2D"});

    // Invalid
    ib::assert_eq(encode(0x110000), Slice<const char16_t>{});
}

IB_TEST(decode_utf16)
{
    auto decode = [](Slice<const char16_t> v)
    {
        const auto s = Slice{ptr::cast<const u16>(v.m_ptr), v.m_len - 1};
        return chr::decode_utf16(s).next().unwrap_or(chr::INVALID);
    };

    ib::assert_eq(decode(u"\u0041"), U'A');
    ib::assert_eq(decode(u"\U0001F600"), U'\U0001F600');
    ib::assert_eq(decode(u""), chr::INVALID);
}

IB_TEST(is_printable)
{
    for (const auto c : ib::Array{U' ', U'a', U'~', U'\u00E9', U'\u4F60', U'\U0001F600', U'\uFFFD'})
    {
        ib::assert_eq(chr::is_printable(c), true);
    }
    for (const auto c :
        ib::Array{U'\0', U'\n', U'\x7F', U'\u00A0', U'\u00AD', U'\u0301', U'\u2028', U'\uE000', U'\U0010FFFF'})
    {
        ib::assert_eq(chr::is_printable(c), false);
    }
}

}  // namespace ib::chr::test
