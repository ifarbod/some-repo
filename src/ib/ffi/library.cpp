// SPDX-FileCopyrightText: 2026 iFarbod
//
// SPDX-License-Identifier: LicenseRef-Proprietary

#include "ib/ffi/library.hpp"

#include "ib/ffi/os_str.hpp"
#include "ib/macros.hpp"
#include "ib/sys/ffi.hpp"

namespace ib::ffi
{

using ffi::OsString;

struct LibPathBuilder
{
    Str prefix;
    Str suffix;

    auto build(Str name) const -> OsString
    {
        if (name.contains('/'))
        {
            // this is a path, not a library name
            return OsString::from_str(name);
        }

        if (name.contains('.'))
        {
            // already has an extension, use it as is
            return OsString::from_str(name);
        }

        auto res = OsString{};
        if (!name.starts_with(prefix))
        {
            res.push_str(prefix);
        }
        res.push_str(name);
        if (!name.ends_with(suffix))
        {
            res.push_str(suffix);
        }
        return res;
    }
};

static auto make_lib_path(Str name) -> OsString
{
#if OS(WINDOWS)
    const auto builder = LibPathBuilder{{}, ".dll"};
#elif OS(MACOS) || OS(IOS) || OS(TVOS)
    const auto builder = LibPathBuilder{"lib", ".dylib"};
#elif !OS(WINDOWS)
    const auto builder = LibPathBuilder{"lib", ".so"};
#endif
    return builder.build(name);
}

Library::Library() = default;

Library::~Library()
{
    if (m_handle == nullptr)
    {
        return;
    }
    sys::unload_library(m_handle);
}

Library::Library(Library&& other) : m_handle{mem::take(other.m_handle)} {}

auto Library::operator=(Library&& other) -> Library&
{
    if (this == &other)
    {
        return *this;
    }
    mem::swap(m_handle, other.m_handle);
    return *this;
}

auto Library::load(Str path) -> Option<Library>
{
    if (path.is_empty())
    {
        return {};
    }

    const auto lib_path = ffi::make_lib_path(path);
    const auto handle = sys::load_library(lib_path.as_ptr());
    if (handle == nullptr)
    {
        return {};
    }

    auto res = Library{};
    res.m_handle = handle;
    return res;
}

auto Library::func(Str name) const -> Func
{
    if (m_handle == nullptr)
    {
        return Func{nullptr};
    }

    const auto os_name = ffi::CString::from_str(name);

    const auto sym = sys::get_symbol(m_handle, os_name.as_ptr());
    return Func{reinterpret_cast<void (*)()>(sym)};
}

}  // namespace ib::ffi
