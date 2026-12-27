// SPDX-FileCopyrightText: 2026 iFarbod
//
// SPDX-License-Identifier: LicenseRef-Proprietary

#include <limits.h>
#include <pwd.h>
#include <stdlib.h>
#include <unistd.h>

#include "ib/macros.hpp"

#if OS(MACOS) || OS(IOS) || OS(TVOS)
#include <mach-o/dyld.h>
#endif

#if OS(FREEBSD) || OS(OPENBSD)
#include <sys/sysctl.h>
#include <sys/types.h>
#endif

#if OS(OPENBSD)
#include <string.h>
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
#if OS(MACOS) || OS(IOS) || OS(TVOS)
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
#if OS(MACOS) || OS(IOS) || OS(TVOS)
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
#elif OS(OPENBSD)
    // OpenBSD has no `/proc/self/exe` (procfs is not mounted by default) and no `KERN_PROC_PATHNAME`,
    // so ask the kernel for the argv array and resolve argv[0] instead, like Rust's `std::env::current_exe`
    i32 mib[4] = {CTL_KERN, KERN_PROC_ARGS, ::getpid(), KERN_PROC_ARGV};
    auto len = usize{0};
    if (::sysctl(mib, 4, nullptr, &len, nullptr, 0) != 0 || len < sizeof(char*))
    {
        return {};
    }

    auto argv_buf = Vec<u8>::with_capacity(len);
    if (::sysctl(mib, 4, argv_buf.as_mut_ptr(), &len, nullptr, 0) != 0 || len < sizeof(char*))
    {
        return {};
    }

    // the kernel hands back the argv pointers themselves, so they point into our own stack
    const auto* argv = reinterpret_cast<const char* const*>(argv_buf.as_ptr());
    if (argv[0] == nullptr || argv[0][0] == '\0')
    {
        return {};
    }

    // an argv[0] with a slash (or a leading dot) is relative to the cwd
    if (argv[0][0] == '.' || ::strchr(argv[0], '/') != nullptr)
    {
        char resolved[PATH_MAX];
        if (::realpath(argv[0], resolved) == nullptr)
        {
            return String::from(argv[0]);
        }
        return String::from(resolved);
    }

    return String::from(argv[0]);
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
    // readlink does not append a terminator, so leave room for one
    const auto len = ::readlink("/proc/self/exe", buf, sizeof(buf) - 1);
    if (len == -1)
    {
        return {};
    }
    buf[usize(len)] = '\0';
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
