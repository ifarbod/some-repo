// SPDX-FileCopyrightText: 2026 iFarbod
//
// SPDX-License-Identifier: LicenseRef-Proprietary

#pragma once

#include "ib/collections/hash/hash_tbl.hpp"

namespace ib::collections::hash
{

template <typename T>
class IB_GSL_OWNER HashSet
{
    struct Entry
    {
        T key;
    };
    HashTbl<Entry> m_inn = {};

public:
    static auto with_capacity(usize min_capacity) -> HashSet
    {
        auto res = HashSet{};
        res.m_inn.reserve(min_capacity);
        return res;
    }

    auto len() const -> usize { return m_inn.len(); }

    auto capacity() const -> usize { return m_inn.cap(); }

    void reserve(usize additional) { m_inn.reserve(additional); }

public:
    auto contains(const auto& val) const -> bool { return m_inn.search(val) != nullptr; }

    // Returns whether the value was newly inserted.
    auto insert(T val) -> bool
    {
        const auto res = m_inn.try_insert({mem::move(val)});
        return !res;
    }

    // Returns whether the value was present in the set.
    auto remove(const auto& val) -> bool { return bool(m_inn.remove(val)); }

    void clear() { m_inn.clear(); }

public:
    // trait: fmt::Display
    void fmt(auto& f) const { f.debug_set().entries(m_inn.iter()).finish(); }
};

}  // namespace ib::collections::hash

namespace ib::collections
{
using hash::HashSet;
}  // namespace ib::collections
