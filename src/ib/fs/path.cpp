// SPDX-FileCopyrightText: 2026 iFarbod
//
// SPDX-License-Identifier: LicenseRef-Proprietary

#include "ib/fs/path.hpp"

#include "ib/ffi/os_str.hpp"
#include "ib/fs/file.hpp"
#include "ib/macros.hpp"

namespace ib::fs
{

static constexpr auto is_path_delim(char c) -> bool
{
#if OS(WINDOWS)
    return c == '/' || c == '\\';
#else
    return c == '/';
#endif
};

struct Components
{
    Str m_str;

public:
    auto len() const -> usize { return m_str.len(); }

    auto next() -> Option<Str>
    {
        if (m_str.is_empty())
        {
            return {};
        }

        const auto a_b = m_str.split_once(is_path_delim).unwrap_or({m_str, {}});
        const auto a = a_b.get<0>();
        const auto b = a_b.get<1>();
        m_str = b;
        return a.is_empty() ? Str{"/"} : a;
    }

    auto next_back() -> Option<Str>
    {
        if (m_str.is_empty())
        {
            return {};
        }

        m_str = m_str.trim_end_matches(is_path_delim);
        if (m_str.is_empty())
        {
            return Str{"/"};
        }

        const auto a_b = m_str.rsplit_once(is_path_delim).unwrap_or({{}, m_str});
        const auto a = a_b.get<0>();
        const auto b = a_b.get<1>();
        m_str = a.is_empty() ? Str{"/"} : a;
        return b;
    }
};

struct FileName
{
    Str m_str;

public:
    auto is_empty() const -> bool { return m_str.is_empty(); }

    auto dot_pos() const -> usize { return m_str.rfind('.').unwrap_or(m_str.len()); }

    auto file_stem() const -> Str
    {
        const auto p = this->dot_pos();
        return m_str[{0, p}];
    }

    auto extension() const -> Str
    {
        const auto p = this->dot_pos();
        return m_str[{p + 1, $}];
    }
};

auto Path::as_str() const -> Str
{
    return m_inn;
}

auto Path::file_name() const -> Str
{
    if (m_inn.is_empty())
    {
        return {};
    }

    auto cmpts = Components{m_inn.as_str()};
    const auto last = cmpts.next_back().unwrap_or("");
    if (last == "" || last == "." || last == ".." || last == "/")
    {
        return {};
    }
    return last;
}

auto Path::extension() const -> Str
{
    const auto file_name = FileName{this->file_name()};
    return file_name.extension();
}

auto Path::file_stem() const -> Str
{
    const auto file_name = FileName{this->file_name()};
    return file_name.file_stem();
}

auto Path::parent() const -> Path
{
    auto cmpts = fs::Components{m_inn};
    cmpts.next_back();

    return Path{cmpts.m_str};
}

auto Path::join(Str path) const -> PathBuf
{
    auto res = PathBuf::from_str(m_inn);
    res.push(Path{path});
    return res;
}

auto Path::is_root() const -> bool
{
    if (m_inn.is_empty())
    {
        return false;
    }

    if (m_inn == "/")
    {
        return true;
    }

    return false;
}

auto Path::is_absolute() const -> bool
{
    if (m_inn.is_empty())
    {
        return false;
    }

    if (m_inn.starts_with('/'))
    {
        return true;
    }

#if OS(WINDOWS)
    // match [a-z]:
    if (m_inn[1] == ':' && chr::is_alpha(m_inn[0]))
    {
        return true;
    }
#endif
    return false;
}

auto Path::is_relative() const -> bool
{
    if (m_inn.is_empty())
    {
        return false;
    }
    return !this->is_absolute();
}

auto Path::exists() const -> bool
{
    const auto m = fs::metadata(*this);
    return m.is_ok();
}

auto Path::is_file() const -> bool
{
    const auto m = fs::metadata(*this);
    return auto{m}.map([](const auto& meta) { return meta.is_file(); }).unwrap_or(false);
}

auto Path::is_dir() const -> bool
{
    const auto m = fs::metadata(*this);
    return auto{m}.map([](const auto& meta) { return meta.is_dir(); }).unwrap_or(false);
}

void Path::fmt(fmt::Formatter& f) const
{
    m_inn.fmt(f);
}

auto PathBuf::from(String s) -> PathBuf
{
    auto res = PathBuf{};
    res.m_inn = mem::move(s);
    return res;
}

auto PathBuf::from_str(Str s) -> PathBuf
{
    auto res = PathBuf{};
    res.push(Path{s});
    return res;
}

auto PathBuf::as_path() const -> Path
{
    return Path{m_inn.as_str()};
}

auto PathBuf::as_str() const -> Str
{
    return m_inn.as_str();
}

auto PathBuf::clone() const -> PathBuf
{
    auto res = PathBuf{};
    res.m_inn = m_inn.clone();
    return res;
}

void PathBuf::clear()
{
    m_inn.clear();
}

void PathBuf::push(Path path)
{
    if (path.is_absolute())
    {
        m_inn.clear();
    }

    auto cmpts = Components{path.m_inn};
    while (auto x = cmpts.next())
    {
        const auto s = *x;
        // skip empty or '.', but don't normalize '..'
        if (s == "" || s == ".")
        {
            continue;
        }
        // use '/' for all platforms!, don't use ugly '\'
        if (!m_inn.is_empty() && !m_inn.ends_with('/'))
        {
            m_inn.push('/');
        }
        m_inn.push_str(s);
    }
}

auto PathBuf::pop() -> bool
{
    if (m_inn.is_empty())
    {
        return false;
    }

    auto cmpts = Components{m_inn.as_str()};
    while (auto s = cmpts.next_back())
    {
        if (!s->is_empty())
        {
            break;
        }
    }

    m_inn.truncate(cmpts.len());
    return true;
}

void PathBuf::set_file_name(Str new_file_name)
{
    if (const auto old_name = this->as_path().file_name(); !old_name.is_empty())
    {
        m_inn.truncate(m_inn.len() - old_name.len());
    }
    this->push(Path{new_file_name});
}

void PathBuf::set_extension(Str new_ext)
{
    const auto file_name = FileName{this->as_path().file_name()};
    if (file_name.is_empty())
    {
        return;
    }

    if (const auto old_ext = file_name.extension(); !old_ext.is_empty())
    {
        m_inn.truncate(m_inn.len() - old_ext.len() - 1);
    }

    if (!new_ext.is_empty())
    {
        m_inn.push('.');
        m_inn.push_str(new_ext);
    }
}

auto PathBuf::join(Path path) const -> PathBuf
{
    auto res = this->clone();
    res.push(path);
    return res;
}

}  // namespace ib::fs
