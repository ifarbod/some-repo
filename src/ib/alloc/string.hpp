// SPDX-FileCopyrightText: 2026 iFarbod
//
// SPDX-License-Identifier: LicenseRef-Proprietary

#pragma once

#include "ib/alloc/vec.hpp"

namespace ib::string
{

using slice::Range;

class IB_GSL_OWNER [[nodiscard("if unused, the String is dropped immediately")]] String
{
    using Buf = Vec<u8>;
    Buf m_buf{};

public:
    static auto with_capacity(usize capacity) -> String;
    static auto from(Str s) -> String;
    static auto from_utf8(Vec<u8> buf) -> String;
    static auto from_utf16(Slice<const u16> buf) -> String;

    auto capacity() const -> usize;
    auto len() const -> usize;
    auto is_empty() const -> bool;
    auto as_ptr() const -> const u8*;

    auto as_str() const -> Str;
    auto as_bytes() const -> Slice<const u8>;
    auto as_mut_vec() IB_LIFETIMEBOUND -> Vec<u8>&;

    auto operator[](usize idx) const -> u8;
    auto operator[](Range ids) const -> Str;

public:
    auto pop() -> Option<char32_t>;

    void push(char32_t c);
    void push_str(Str s);

    void reserve(usize amt);
    void truncate(usize len);
    void clear();

    void extend(auto iter) { m_buf.extend(mem::move(iter)); }

public:
    auto iter() const { return m_buf.iter(); }

    auto iter_mut() { return m_buf.iter_mut(); }

    auto find(auto&& p) const -> Option<usize> { return this->as_str().find(p); }

    auto rfind(auto&& p) const -> Option<usize> { return this->as_str().rfind(p); }

    auto contains(auto&& p) const -> bool { return this->as_str().contains(p); }

    auto starts_with(auto&& p) const -> bool { return this->as_str().starts_with(p); }

    auto ends_with(auto&& p) const -> bool { return this->as_str().ends_with(p); }

    template <typename T>
    auto parse() const -> Option<T>
    {
        return this->as_str().template parse<T>();
    }

public:
    // trait: ops::Eq
    friend auto operator==(const String& a, const String& b) -> bool;
    friend auto operator==(const String& a, Str b) -> bool;
    friend auto operator==(Str a, const String& b) -> bool;

    // trait: Deref<Str>
    auto operator*() const -> Str { return this->as_str(); }

    // trait: fmt::Display
    void fmt(auto& f) const { return this->as_str().fmt(f); }

    // trait: Clone
    auto clone() const -> String;

    // trait: fmt::Write
    void write_str(Str s);

    // trait: serde::Serialize
    void serialize(auto& s) const { s.serialize_str(this->as_str()); }

    // trait: hash::Hash
    void hash(auto& state) const { this->as_str().hash(state); }
};

auto format(const fmt::Fmts& fmts, const auto&... args) -> String
{
    auto out = String{};
    fmt::write(out, fmts, args...);
    return out;
}

}  // namespace ib::string

namespace ib
{
using string::String;
}  // namespace ib
