// SPDX-FileCopyrightText: 2026 iFarbod
//
// SPDX-License-Identifier: LicenseRef-Proprietary

#include "ib/macros.hpp"

#include <unistd.h>
#include <stdlib.h>
#include <limits.h>
#include <pwd.h>

#if OS(MACOS) || OS(IOS)
#include <mach-o/dyld.h>
#endif

#if OS(FREEBSD)
#include <sys/types.h>
#include <sys/sysctl.h>
#endif

#if OS(EMSCRIPTEN)
#include <emscripten.h>
#endif

#include "ib/sys/posix/env.hpp"

namespace ib::sys::posix
{

auto getenv(const char* key) -> String
{
    const auto c_val = ::getenv(key);
    return String::from(c_val);
}

auto setenv(const char* key, const char* val) -> bool
{
    if (val == nullptr)
    {
        return ::unsetenv(key) != -1;
    }

    return ::setenv(key, val, 1) != -1;
}

auto unsetenv(const char* key) -> bool
{
    return ::unsetenv(key) != -1;
}

auto home_dir() -> String
{
    // `HOME` first (emscripten and containers do not necessarily populate passwd), then passwd
    auto home = getenv("HOME");
    if (!home.is_empty())
    {
        return home;
    }

    const auto uid = getuid();
    const auto usr = getpwuid(uid);
    if (!usr || !usr->pw_dir)
    {
        return {};
    }

    return String::from(usr->pw_dir);
}

auto temp_dir() -> String
{
#if OS(MACOS) || OS(IOS)
    char buf[PATH_MAX];
    if (::confstr(_CS_DARWIN_USER_TEMP_DIR, buf, sizeof(buf)) <= 0)
    {
        return {};
    }
    return String::from(buf);
#else
    // like Rust's `std::env::temp_dir`: `TMPDIR` when set, `/tmp` otherwise (bionic has no `/tmp`, and the
    // shell-writable directory is `/data/local/tmp`)
    auto tmpdir = getenv("TMPDIR");
    if (!tmpdir.is_empty())
    {
        return tmpdir;
    }
#if OS(ANDROID)
    return String::from("/data/local/tmp");
#else
    return String::from("/tmp");
#endif
#endif
}

auto current_exe() -> String
{
    char buf[1024];
#if OS(MACOS) || OS(IOS)
    auto size = uint32_t{sizeof(buf)};
    if (_NSGetExecutablePath(buf, &size) != 0)
    {
        return {};
    }
#elif OS(FREEBSD)
    // FreeBSD has no `/proc/self/exe` without procfs, and the path there is `/proc/curproc/file`
    i32 mib[4] = {CTL_KERN, KERN_PROC, KERN_PROC_PATHNAME, -1};
    auto len = sizeof(buf);
    if (::sysctl(mib, 4, buf, &len, nullptr, 0) != 0 || len == 0)
    {
        return {};
    }
#elif OS(EMSCRIPTEN)
    // the wasm module has no `/proc`: ask the node runtime for the script path
    auto* exe = ::emscripten_run_script_string(
        "typeof process !== 'undefined' && process.argv && process.argv[1] ? process.argv[1] : ''");
    if (exe == nullptr)
    {
        return {};
    }
    auto res = String::from(exe);
    ::free(exe);
    return res;
#else
    if (::readlink("/proc/self/exe", buf, sizeof(buf)) == -1)
    {
        return {};
    }
#endif
    return String::from(buf);
}

auto getcwd() -> String
{
    char buf[1024];
    const auto s = ::getcwd(buf, sizeof(buf));
    return String::from(s);
}

auto chdir(const char* path) -> bool
{
    return ::chdir(path) != -1;
}

}  // namespace ib::sys::posix
