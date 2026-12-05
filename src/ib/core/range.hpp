// SPDX-FileCopyrightText: 2026 iFarbod
//
// SPDX-License-Identifier: LicenseRef-Proprietary

#pragma once

#include "ib/macros.hpp"

#include "ib/core/num.hpp"
#include "ib/core/iter.hpp"

IB_WARNING_DISABLE_CLANG("-Wdollar-in-identifier-extension")

namespace ib::range
{

struct End
{
};
static constexpr auto $ = End{};

template <typename T>
struct Iter : iter::Iterator<T>
{
    T m_val;
    T m_end;

public:
    auto next() -> Option<T>
    {
        if (m_val == m_end)
        {
            return {};
        }
        return m_val++;
    }

public:
    auto operator==(iter::End) const -> bool { return m_val >= m_end; }

    auto operator*() const -> T { return m_val; }

    auto operator++() -> T { return m_val++; }
};

template <typename T = usize>
struct Range
{
    T m_start;
    T m_end;

public:
    constexpr Range(T end) : m_start{0}, m_end{end} {}
    constexpr Range(T start, T end) : m_start{start}, m_end{end} {}
    constexpr Range(T start, End) : m_start{start}, m_end{num::Int<T>::MAX} {}

    constexpr auto wrap(T len) const -> Range
    {
        const auto s = m_start < len ? m_start : len;
        const auto e = m_end < len ? m_end : len;
        return {s, e};
    }

    constexpr auto len() const -> usize { return m_start < m_end ? usize(m_end - m_start) : 0UL; }

public:
    // trait: fmt::Display
    void fmt(auto& f) const
    {
        if (m_end == num::Int<T>::MAX)
        {
            f.write_fmt("{}..$", m_start);
        }
        else
        {
            f.write_fmt("{}..{}", m_start, m_end);
        }
    }

public:
    friend auto begin(Range self) -> Iter<T> { return {{}, self.m_start, self.m_end}; }

    friend auto end([[maybe_unused]] Range self) -> iter::End { return {}; }
};

}  // namespace ib::range

namespace ib::ops
{
using range::Range;
}  // namespace ib::ops

namespace ib
{
using range::$;
using range::Range;
}  // namespace ib
