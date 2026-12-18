// SPDX-FileCopyrightText: 2026 iFarbod
//
// SPDX-License-Identifier: LicenseRef-Proprietary

#include "ib/bench/filter.hpp"

namespace ib::bench
{

namespace detail
{

auto glob_match(Str pattern, Str text) -> bool
{
    constexpr auto NONE = ~usize{0};

    auto p = usize{0};
    auto t = usize{0};

    // the last `*` that was passed, and how much of the text it has been made to cover so far
    auto star = NONE;
    auto mark = usize{0};

    while (t < text.len())
    {
        if (p < pattern.len() && pattern[p] == '*')
        {
            star = p;
            mark = t;
            p += 1;
        }
        else if (p < pattern.len() && (pattern[p] == '?' || pattern[p] == text[t]))
        {
            p += 1;
            t += 1;
        }
        else if (star != NONE)
        {
            // no match this way: let the last `*` cover one more character and try again from there
            mark += 1;
            t = mark;
            p = star + 1;
        }
        else
        {
            return false;
        }
    }

    // the text is used up, what is left of the pattern may only be stars
    while (p < pattern.len() && pattern[p] == '*')
    {
        p += 1;
    }
    return p == pattern.len();
}

}  // namespace detail

auto Filter::parse(Str spec) -> Filter
{
    auto res = Filter{};

    if (!spec.is_empty() && spec[0] == '-')
    {
        res.m_negative = true;
        spec = spec[{1, $}];
    }

    // `all` is how upstream spells "everything"; the empty pattern already is that
    if (spec == "all" && !res.m_negative)
    {
        spec = {};
    }

    res.m_is_glob = spec.contains('*') || spec.contains('?');
    res.m_pattern = String::from(spec);
    return res;
}

auto Filter::matches(Str name) const -> bool
{
    const auto pattern = m_pattern.as_str();

    auto selected = true;
    if (m_is_glob)
    {
        selected = detail::glob_match(pattern, name);
    }
    else if (!pattern.is_empty())
    {
        selected = name.contains(pattern);
    }
    return selected != m_negative;
}

}  // namespace ib::bench
