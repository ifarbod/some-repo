-- SPDX-FileCopyrightText: 2026 iFarbod
--
-- SPDX-License-Identifier: LicenseRef-Proprietary

-- ib: zero-STL, Rust-inspired foundational library for modern C++23

set_project("ib")
set_xmakever("3.1.0")

add_rules("mode.debug", "mode.releasedbg", "mode.release")
add_rules("plugin.compile_commands.autoupdate")

set_languages("cxx26")

set_allowedplats("windows", "mingw", "linux", "macosx", "iphoneos", "appletvos", "bsd", "cross", "android", "wasm")
set_defaultplat("windows")
set_allowedarchs(
    "windows|x86",
    "windows|x64",
    "windows|arm64",

    "mingw|x86_64",
    "mingw|i386",
    "mingw|arm64",

    "linux|x86_64",
    "linux|i386",
    "linux|arm64",
    "linux|armv7",
    "linux|riscv64",
    "linux|loong64",
    "linux|ppc64el",
    "linux|s390x",

    "macosx|x86_64",
    "macosx|arm64",

    "iphoneos|x86_64",
    "iphoneos|arm64",

    "appletvos|arm64",

    "bsd|x86_64",
    "bsd|arm64",
    "bsd|riscv64",
    "bsd|powerpc64",

    "cross|x86_64",
    "cross|arm64",

    "android|armeabi-v7a",
    "android|arm64-v8a",
    "android|riscv64",
    "android|x86",
    "android|x86_64",

    "wasm|wasm32",
    "wasm|wasm64"
)
set_defaultarchs("windows|x64", "mingw|x86_64", "linux|x86_64", "macosx|arm64", "iphoneos|arm64", "appletvos|arm64", "bsd|x86_64", "android|arm64-v8a", "wasm|wasm32")
set_allowedmodes("debug", "releasedbg", "release")
set_defaultmode("debug")

add_includedirs("src")

-- MARK: options

option("lto", { description = "Build using link time optimization", default = true })

option("macos_sdk", { description = "Path to MacOSX.sdk, for cross-compiling macOS with clang from Windows or Linux" })

option("iphoneos_sdk", { description = "Path to iPhoneOS.sdk, for cross-compiling iOS with clang from Windows or Linux" })

option("appletvos_sdk", { description = "Path to AppleTVOS.sdk, for cross-compiling tvOS with clang from Windows or Linux" })

option("ibx_toml_preserve_order", { description = "Use insertion-ordered map for toml::Table, matching toml's preserve_order feature", default = false })

-- MARK: toolchains

-- xmake's clang toolchain passes neither a target triple nor a sysroot when cross-compiling Apple platforms
local apple_target
local apple_sdk
if is_plat("macosx") and not is_host("macosx") then
    apple_target = (is_arch("x86_64") and "x86_64" or "arm64") .. "-apple-macos13.3"
    apple_sdk = get_config("macos_sdk")
elseif has_config("iphoneos_sdk") then
    apple_sdk = get_config("iphoneos_sdk")
    local arch = is_arch("x86_64") and "x86_64" or "arm64"
    if apple_sdk:find("iPhoneSimulator", 1, true) then
        apple_target = arch .. "-apple-ios17.5-simulator"
    else
        apple_target = arch .. "-apple-ios17.5"
    end
elseif has_config("appletvos_sdk") then
    apple_sdk = get_config("appletvos_sdk")
    apple_target = "arm64-apple-tvos15.0"
end

if apple_target then
    local apple_flags = { "--target=" .. apple_target }
    if apple_sdk then
        table.join2(apple_flags, { "-isysroot", apple_sdk })
    end
    add_cxflags(apple_flags, { force = true })
    if is_host("macosx") then
        add_ldflags(apple_flags, { force = true })
    else
        add_ldflags(apple_flags, "-fuse-ld=lld", { force = true })
    end
end

-- windows.h defines min/max macros that clash with ib::cmp, nothing relies on them
if is_plat("windows", "mingw") then
    add_defines("NOMINMAX")
end

-- MinGW: link the runtime statically, the test binary runs without the toolchain's DLLs on PATH
if is_plat("mingw") then
    add_ldflags("-static", "-static-libstdc++", "-static-libgcc", { force = true })
end

if is_mode("release") then
    set_strip("all")
elseif is_plat("iphoneos") and is_mode("releasedbg") then
    set_strip("none")
end

if is_mode("release", "releasedbg") and has_config("lto") then
    set_policy("build.optimization.lto", true)
end

-- warning sets per compiler family
local msvc_driver = get_config("toolchain")
local is_msvc_driver = is_plat("windows") and (msvc_driver == nil or msvc_driver == "msvc")
if is_msvc_driver then
    add_cxflags("/W4", "/WX", "/w14265", "/w15038", "/diagnostics:caret", "/Zc:preprocessor", "/bigobj",
        { tools = { "cl" } })
else
    set_warnings("all", "extra", "pedantic")

    local gcc_tools = { "gcc", "gxx" }
    local clang_tools = { "clang", "clangxx", "clang_cl", "clang-cl", "zig_cc", "zig_cxx" }

    add_cxflags("-Wshadow", "-Wcast-align", "-Wcast-qual", "-Wconversion", "-Wsign-conversion", "-Wdouble-promotion",
        "-Wnull-dereference", "-Wformat=2", "-Wimplicit-fallthrough", { tools = gcc_tools })
    add_cxxflags("-Wnon-virtual-dtor", "-Woverloaded-virtual", "-Wsuggest-override", "-Wold-style-cast",
        { tools = gcc_tools })
    -- FARPROC -> real signature is the GetProcAddress protocol
    add_cxflags("-Wno-cast-function-type", { tools = gcc_tools })
    -- TSAN does not support standalone fences (ib::sync::fence), the warning is unavoidable
    add_cxflags("-Wno-tsan", { tools = gcc_tools })

    -- xmake's generated preprocessor line markers use the GNU extension form
    add_cxflags("-Wno-gnu-line-marker", { tools = clang_tools })

    -- every supported compiler is warning-free with the flags above
    add_cxflags("-Werror", { tools = table.join(gcc_tools, clang_tools) })

    add_cxflags("-Wold-style-cast", "-Werror=old-style-cast")
end

-- the sources contain UTF-8 literals (chr's tests, docs): MSVC assumes the local code page otherwise
add_cxflags("/utf-8", { tools = { "cl", "clang_cl" } })

-- MARK: targets

-- what the executables need on top of the library: system libraries, and on wasm the pthread flags
local function add_executable_settings()
    if is_plat("linux") then
        add_syslinks("dl", "pthread", "m", "rt")
    elseif is_plat("bsd") then
        add_syslinks("pthread", "m")
    elseif is_plat("wasm") then
        -- node runs the .js glue, and the thread/synchronization modules need pthreads
        set_extension(".js")
        add_cxflags("-pthread")
        add_ldflags("-pthread", { force = true })
    end
end

target("ib", function()
    set_default(true)
    set_kind("static")

    -- the tests and the benchmark suites are compiled into their own executables
    add_files("src/ib/**.cpp|**_test.cpp|**_bench.cpp|sys/**.cpp")

    if is_plat("windows", "mingw") then
        add_files("src/ib/sys/windows/*.cpp")
    else
        add_files("src/ib/sys/posix/*.cpp")
    end

    add_headerfiles("src/ib/**.hpp", { install = false })

    if is_plat("android") then
        add_cxflags("-fPIC")
    end

    if is_plat("wasm") then
        add_cxflags("-pthread")
    end

    -- SymInitialize and friends (sys/windows/backtrace.cc), the registry (bench/sysinfo.cpp)
    if is_plat("windows", "mingw") then
        add_syslinks("dbghelp", "advapi32", { public = true })
    end
end)

target("ib-test", function()
    set_default(true)
    set_kind("binary")
    add_deps("ib")

    add_files("src/ib/**_test.cpp")

    add_executable_settings()
end)

-- The benchmark suites (`*_bench.cpp`, next to the module they measure) and the runner.
--
-- `ib-bench-pad16`, `ib-bench-pad32` and `ib-bench-pad48` are the same program with that many bytes in front of
-- its code, for the comparison with upstream: see tools/bench/pad.cpp.
for _, pad in ipairs({ 0, 16, 32, 48 }) do
    target(pad == 0 and "ib-bench" or ("ib-bench-pad" .. pad), function()
        -- built on demand, so the usual library build stays fast: xmake build ib-bench
        set_default(false)
        set_kind("binary")
        add_deps("ib")

        -- the pad is linked first: what comes after it is what it moves
        add_files("tools/bench/pad.cpp", { defines = "IB_BENCH_PAD=" .. pad })
        add_files("src/ib/**_bench.cpp", "tools/bench/main.cpp")

        add_executable_settings()
    end)
end

-- MARK: ibx

-- extensions to ib, see docs/TOML.md
target("ibx", function()
    set_default(true)
    set_kind("static")
    add_deps("ib")

    add_includedirs("src/ibx", { public = true })
    add_files("src/ibx/**.cpp|**_test.cpp|**_bench.cpp")
    add_headerfiles("src/ibx/**.hpp", { install = false })

    if has_config("ibx_toml_preserve_order") then
        add_defines("IB_TOML_PRESERVE_ORDER", { public = true })
    end

    if is_plat("android") then
        add_cxflags("-fPIC")
    end

    if is_plat("wasm") then
        add_cxflags("-pthread")
    end
end)

target("ibx-test", function()
    set_default(true)
    set_kind("binary")
    add_deps("ibx")

    if is_plat("mingw") then
        -- the tests of serde have more sections than a normal object file can have
        add_cxflags("-Wa,-mbig-obj")
    end

    if is_plat("wasm") then
        -- the tests nest values deeper than the default stack of 64 KB allows
        add_ldflags("-sSTACK_SIZE=8MB", "-sINITIAL_MEMORY=256MB", { force = true })
    end

    -- app_test.cpp has the main function of the test runner
    add_files("src/ibx/**_test.cpp", "src/ib/test/app_test.cpp")

    add_executable_settings()
end)

-- built on demand: xmake build ibx-bench
target("ibx-bench", function()
    set_default(false)
    set_kind("binary")
    add_deps("ibx")

    add_files("src/ibx/**_bench.cpp", "tools/bench/main.cpp")

    add_executable_settings()
end)

-- MARK: examples

-- built on demand: xmake build -g examples, see examples/README.md
for _, name in ipairs({ "array", "json5", "tuple" }) do
    target("example-" .. name, function()
        set_default(false)
        set_group("examples")
        set_kind("binary")
        add_deps("ibx")

        add_files("examples/" .. name .. "/*.cpp")

        add_executable_settings()
    end)
end
