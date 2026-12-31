// SPDX-FileCopyrightText: 2026 iFarbod
//
// SPDX-License-Identifier: LicenseRef-Proprietary

#pragma once

#include "ib/types.hpp"

// NOLINTBEGIN(cppcoreguidelines-macro-usage)

// MARK: compiler

#ifdef __clang__
#define IB_COMPILER_CLANG 1
#else
#define IB_COMPILER_CLANG 0
#endif

#ifdef __GNUC__
#define IB_COMPILER_GCC 1
#else
#define IB_COMPILER_GCC 0
#endif

#ifdef _MSC_VER
#define IB_COMPILER_MSVC 1
#else
#define IB_COMPILER_MSVC 0
#endif

#if !IB_COMPILER_CLANG && !IB_COMPILER_GCC && !IB_COMPILER_MSVC
#define IB_COMPILER_UNKNOWN 1
#else
#define IB_COMPILER_UNKNOWN 0
#endif

#if IB_COMPILER_CLANG
#if __clang_major__ < 21
#error "Clang version 21 or higher is required"
#endif
#elif IB_COMPILER_GCC
// an experimental toolchain (e.g. musl CI) can lower the requirement with -DIB_MIN_GCC=15
#ifndef IB_MIN_GCC
#define IB_MIN_GCC 16
#endif
#if __GNUC__ < IB_MIN_GCC
#error "GCC version 16 or higher is required"
#endif
#elif IB_COMPILER_MSVC
#if _MSC_VER < 1951
#error "MSVC version 19.51 or higher is required"
#endif
#endif

#define COMPILER(IB_FEATURE) (IB_COMPILER_##IB_FEATURE)

// MARK: os

#ifdef _WIN32
#define IB_OS_WINDOWS 1
#else
#define IB_OS_WINDOWS 0
#endif

#ifdef __ANDROID__
#define IB_OS_ANDROID 1
#else
#define IB_OS_ANDROID 0
#endif

#ifdef __EMSCRIPTEN__
#define IB_OS_EMSCRIPTEN 1
#else
#define IB_OS_EMSCRIPTEN 0
#endif

#ifdef __ENVIRONMENT_MAC_OS_X_VERSION_MIN_REQUIRED__
#define IB_OS_MACOS 1
#else
#define IB_OS_MACOS 0
#endif

#ifdef __ENVIRONMENT_IPHONE_OS_VERSION_MIN_REQUIRED__
#define IB_OS_IOS 1
#else
#define IB_OS_IOS 0
#endif

#ifdef __ENVIRONMENT_TV_OS_VERSION_MIN_REQUIRED__
#define IB_OS_TVOS 1
#else
#define IB_OS_TVOS 0
#endif

#ifdef __linux__
#define IB_OS_LINUX 1
#else
#define IB_OS_LINUX 0
#endif

#ifdef __FreeBSD__
#define IB_OS_FREEBSD 1
#else
#define IB_OS_FREEBSD 0
#endif

#ifdef __OpenBSD__
#define IB_OS_OPENBSD 1
#else
#define IB_OS_OPENBSD 0
#endif

#ifdef __NetBSD__
#define IB_OS_NETBSD 1
#else
#define IB_OS_NETBSD 0
#endif

#ifdef __DragonFly__
#define IB_OS_DRAGONFLY 1
#else
#define IB_OS_DRAGONFLY 0
#endif

#ifdef __sun__
#define IB_OS_SOLARIS 1
#else
#define IB_OS_SOLARIS 0
#endif

#ifdef __illumos__
#define IB_OS_ILLUMOS 1
#else
#define IB_OS_ILLUMOS 0
#endif

#ifdef __OHOS__
#define IB_OS_OHOS 1
#else
#define IB_OS_OHOS 0
#endif

#if !IB_OS_WINDOWS && !IB_OS_ANDROID && !IB_OS_EMSCRIPTEN && !IB_OS_MACOS && !IB_OS_IOS && !IB_OS_TVOS &&      \
    !IB_OS_LINUX && !IB_OS_FREEBSD && !IB_OS_OPENBSD && !IB_OS_NETBSD && !IB_OS_DRAGONFLY && !IB_OS_SOLARIS && \
    !IB_OS_ILLUMOS && !IB_OS_OHOS
#define IB_OS_UNKNOWN 1
#else
#define IB_OS_UNKNOWN 0
#endif

#define OS(IB_FEATURE) (IB_OS_##IB_FEATURE)

// MARK: arch

// MARK: arch

#if defined(__amd64__) || defined(_M_AMD64)
#define IB_ARCH_AMD64 1
#else
#define IB_ARCH_AMD64 0
#endif

#if defined(__i386__) || defined(_M_IX86)
#define IB_ARCH_I386 1
#else
#define IB_ARCH_I386 0
#endif

#if defined(__aarch64__) || defined(_M_ARM64)
#define IB_ARCH_AARCH64 1
#else
#define IB_ARCH_AARCH64 0
#endif

#if defined(__arm__) || defined(_M_ARM)
#define IB_ARCH_ARM 1
#else
#define IB_ARCH_ARM 0
#endif

#if defined(__powerpc64__) || defined(__ppc64__)
#define IB_ARCH_PPC64 1
#else
#define IB_ARCH_PPC64 0
#endif

#ifdef __mips64
#define IB_ARCH_MIPS64 1
#else
#define IB_ARCH_MIPS64 0
#endif

#if defined(__riscv) && __riscv_xlen == 64
#define IB_ARCH_RISCV64 1
#else
#define IB_ARCH_RISCV64 0
#endif

#ifdef __s390x__
#define IB_ARCH_S390X 1
#else
#define IB_ARCH_S390X 0
#endif

#ifdef __loongarch64
#define IB_ARCH_LOONGARCH64 1
#else
#define IB_ARCH_LOONGARCH64 0
#endif

#if !IB_ARCH_AMD64 && !IB_ARCH_I386 && !IB_ARCH_AARCH64 && !IB_ARCH_ARM && !IB_ARCH_PPC64 && !IB_ARCH_MIPS64 && \
    !IB_ARCH_RISCV64 && !IB_ARCH_S390X && !IB_ARCH_LOONGARCH64
#define IB_ARCH_UNKNOWN 1
#else
#define IB_ARCH_UNKNOWN 0
#endif

#define ARCH(IB_FEATURE) (IB_ARCH_##IB_FEATURE)

// MARK: endian

#if defined(__BYTE_ORDER__) && defined(__ORDER_BIG_ENDIAN__) && __BYTE_ORDER__ == __ORDER_BIG_ENDIAN__
#define IB_ENDIAN_BIG 1
#else
// every compiler that does not expose `__BYTE_ORDER__` (msvc) targets a little endian arch
#define IB_ENDIAN_BIG 0
#endif

#define IB_ENDIAN_LITTLE (!IB_ENDIAN_BIG)

// MARK: cache line

// Apple silicon uses 128-byte cache lines, everything else 64.
#if defined(__APPLE__) && defined(__aarch64__)
inline constexpr u32 IB_HOST_CACHE_LINE_SIZE = 128;
#else
inline constexpr u32 IB_HOST_CACHE_LINE_SIZE = 64;
#endif
#define IB_ALIGN_TO_CACHE_LINE alignas(IB_HOST_CACHE_LINE_SIZE)

// MARK: warnings

// useful macros for disabling warnings in a cross-platform way
// usage:
// IB_WARNING_PUSH
// IB_WARNING_DISABLE_GCC_CLANG("-Wfloat-equal")
// IB_WARNING_DISABLE_MSVC(4800)
// code that triggers the warning
// IB_WARNING_POP
//
// or, using the compiler-specific push/pop pairs:
// IB_WARNING_DISABLE_CLANG_PUSH("-Wfloat-equal")
// code
// IB_WARNING_DISABLE_CLANG_POP

#define IB_PRAGMA_TO_STR(x) _Pragma(#x)

#if COMPILER(CLANG) && !defined(__SAFE_CXX__)

#define IB_WARNING_PUSH IB_PRAGMA_TO_STR(clang diagnostic push)
#define IB_WARNING_POP IB_PRAGMA_TO_STR(clang diagnostic pop)

#define IB_WARNING_DISABLE_CLANG(warning) IB_PRAGMA_TO_STR(clang diagnostic ignored warning)
#define IB_WARNING_DISABLE_CLANG_PUSH(warning) \
    IB_WARNING_PUSH                            \
    IB_WARNING_DISABLE_CLANG(warning)
#define IB_WARNING_DISABLE_CLANG_POP IB_WARNING_POP

#define IB_WARNING_DISABLE_GCC(warning)
#define IB_WARNING_DISABLE_GCC_PUSH(warning)
#define IB_WARNING_DISABLE_GCC_POP

#define IB_WARNING_DISABLE_MSVC(warning)
#define IB_WARNING_DISABLE_MSVC_PUSH(warning)
#define IB_WARNING_DISABLE_MSVC_POP

#define IB_WARNING_DISABLE_GCC_CLANG(warning) IB_WARNING_DISABLE_CLANG(warning)
#define IB_WARNING_DISABLE_GCC_CLANG_PUSH(warning) \
    IB_WARNING_PUSH                                \
    IB_WARNING_DISABLE_GCC_CLANG(warning)
#define IB_WARNING_DISABLE_GCC_CLANG_POP IB_WARNING_POP

#define IB_WARNING_DISABLE_DEPRECATED                     \
    IB_WARNING_DISABLE_CLANG("-Wdeprecated-declarations") \
    IB_WARNING_DISABLE_CLANG("-Wdeprecated-pragma")

#elifdef __SAFE_CXX__
// safe-c refuses pragmas that lower diagnostics; its checks are the point, so the suppressions become no-ops

#define IB_WARNING_PUSH
#define IB_WARNING_POP

#define IB_WARNING_DISABLE_CLANG(warning)
#define IB_WARNING_DISABLE_CLANG_PUSH(warning)
#define IB_WARNING_DISABLE_CLANG_POP

#define IB_WARNING_DISABLE_GCC(warning)
#define IB_WARNING_DISABLE_GCC_PUSH(warning)
#define IB_WARNING_DISABLE_GCC_POP

#define IB_WARNING_DISABLE_MSVC(warning)
#define IB_WARNING_DISABLE_MSVC_PUSH(warning)
#define IB_WARNING_DISABLE_MSVC_POP

#define IB_WARNING_DISABLE_GCC_CLANG(warning)
#define IB_WARNING_DISABLE_GCC_CLANG_PUSH(warning)
#define IB_WARNING_DISABLE_GCC_CLANG_POP

#define IB_WARNING_DISABLE_DEPRECATED

#elif COMPILER(GCC)

#define IB_WARNING_PUSH IB_PRAGMA_TO_STR(GCC diagnostic push)
#define IB_WARNING_POP IB_PRAGMA_TO_STR(GCC diagnostic pop)

#define IB_WARNING_DISABLE_CLANG(warning)
#define IB_WARNING_DISABLE_CLANG_PUSH(warning)
#define IB_WARNING_DISABLE_CLANG_POP

#define IB_WARNING_DISABLE_GCC(warning) IB_PRAGMA_TO_STR(GCC diagnostic ignored warning)
#define IB_WARNING_DISABLE_GCC_PUSH(warning) \
    IB_WARNING_PUSH                          \
    IB_WARNING_DISABLE_GCC(warning)
#define IB_WARNING_DISABLE_GCC_POP IB_WARNING_POP

#define IB_WARNING_DISABLE_MSVC(warning)
#define IB_WARNING_DISABLE_MSVC_PUSH(warning)
#define IB_WARNING_DISABLE_MSVC_POP

#define IB_WARNING_DISABLE_GCC_CLANG(warning) IB_WARNING_DISABLE_GCC(warning)
#define IB_WARNING_DISABLE_GCC_CLANG_PUSH(warning) \
    IB_WARNING_PUSH                                \
    IB_WARNING_DISABLE_GCC_CLANG(warning)
#define IB_WARNING_DISABLE_GCC_CLANG_POP IB_WARNING_POP

#define IB_WARNING_DISABLE_DEPRECATED IB_WARNING_DISABLE_GCC("-Wdeprecated-declarations")

#elif COMPILER(MSVC)

#undef IB_PRAGMA_TO_STR

#define IB_WARNING_PUSH __pragma(warning(push))
#define IB_WARNING_POP __pragma(warning(pop))

#define IB_WARNING_DISABLE_CLANG(warning)
#define IB_WARNING_DISABLE_CLANG_PUSH(warning)
#define IB_WARNING_DISABLE_CLANG_POP

#define IB_WARNING_DISABLE_GCC(warning)
#define IB_WARNING_DISABLE_GCC_PUSH(warning)
#define IB_WARNING_DISABLE_GCC_POP

// the parameter must not be called `warning`, it would replace the pragma's own token too
#define IB_WARNING_DISABLE_MSVC(number) __pragma(warning(disable : number))
#define IB_WARNING_DISABLE_MSVC_PUSH(number) \
    IB_WARNING_PUSH                          \
    IB_WARNING_DISABLE_MSVC(number)
#define IB_WARNING_DISABLE_MSVC_POP IB_WARNING_POP

#define IB_WARNING_DISABLE_GCC_CLANG(warning)
#define IB_WARNING_DISABLE_GCC_CLANG_PUSH(warning)
#define IB_WARNING_DISABLE_GCC_CLANG_POP

#define IB_WARNING_DISABLE_DEPRECATED \
    IB_WARNING_DISABLE_MSVC(4996)     \
    IB_WARNING_DISABLE_MSVC(4995)

#else

#define IB_WARNING_PUSH
#define IB_WARNING_POP

#define IB_WARNING_DISABLE_CLANG(warning)
#define IB_WARNING_DISABLE_CLANG_PUSH(warning)
#define IB_WARNING_DISABLE_CLANG_POP

#define IB_WARNING_DISABLE_GCC(warning)
#define IB_WARNING_DISABLE_GCC_PUSH(warning)
#define IB_WARNING_DISABLE_GCC_POP

#define IB_WARNING_DISABLE_MSVC(warning)
#define IB_WARNING_DISABLE_MSVC_PUSH(warning)
#define IB_WARNING_DISABLE_MSVC_POP

#define IB_WARNING_DISABLE_GCC_CLANG(warning)
#define IB_WARNING_DISABLE_GCC_CLANG_PUSH(warning)
#define IB_WARNING_DISABLE_GCC_CLANG_POP

#define IB_WARNING_DISABLE_DEPRECATED

#endif

// MARK: diagnostics

// compiler-agnostic wrappers over the family above, for the few places that have to silence one
// diagnostic on every compiler at once. each argument has to name a real warning of its compiler,
// pick the IB_WARNING_DISABLE_* macro of the compilers that have one otherwise
// usage:
// IB_DIAGNOSTIC_PUSH
// IB_DIAGNOSTIC_IGNORE("-Wfloat-equal", "-Wfloat-equal", 4800)
// code that triggers the warning
// IB_DIAGNOSTIC_POP

#define IB_DIAGNOSTIC_PUSH IB_WARNING_PUSH
#define IB_DIAGNOSTIC_POP IB_WARNING_POP

#define IB_DIAGNOSTIC_IGNORE(clang_warning, gcc_warning, msvc_warning) \
    IB_WARNING_DISABLE_CLANG(clang_warning)                            \
    IB_WARNING_DISABLE_GCC(gcc_warning)                                \
    IB_WARNING_DISABLE_MSVC(msvc_warning)

// MARK: thread safety

// clang's thread safety analysis, enabled with -Wthread-safety. the attributes are part of a function's
// interface and belong in the header, next to the declaration they describe. other compilers erase them.
#if COMPILER(CLANG)
#define IB_THREAD_SAFETY_ATTRIBUTE__(x) __attribute__((x))
#else
#define IB_THREAD_SAFETY_ATTRIBUTE__(x)
#endif

#define IB_CAPABILITY(...) IB_THREAD_SAFETY_ATTRIBUTE__(capability(__VA_ARGS__))
#define IB_SCOPED_CAPABILITY IB_THREAD_SAFETY_ATTRIBUTE__(scoped_lockable)
// reentrant_capability is newer than the clang 21 baseline, e.g. the Android NDK's clang does not have it yet
#if COMPILER(CLANG)
#if __has_attribute(reentrant_capability)
#define IB_REENTRANT_CAPABILITY IB_THREAD_SAFETY_ATTRIBUTE__(reentrant_capability)
#else
#define IB_REENTRANT_CAPABILITY
#endif
#else
#define IB_REENTRANT_CAPABILITY
#endif

#define IB_GUARDED_BY(...) IB_THREAD_SAFETY_ATTRIBUTE__(guarded_by(__VA_ARGS__))
#define IB_PT_GUARDED_BY(...) IB_THREAD_SAFETY_ATTRIBUTE__(pt_guarded_by(__VA_ARGS__))

#define IB_ACQUIRED_BEFORE(...) IB_THREAD_SAFETY_ATTRIBUTE__(acquired_before(__VA_ARGS__))
#define IB_ACQUIRED_AFTER(...) IB_THREAD_SAFETY_ATTRIBUTE__(acquired_after(__VA_ARGS__))

#define IB_REQUIRES(...) IB_THREAD_SAFETY_ATTRIBUTE__(requires_capability(__VA_ARGS__))
#define IB_REQUIRES_SHARED(...) IB_THREAD_SAFETY_ATTRIBUTE__(requires_shared_capability(__VA_ARGS__))

#define IB_ACQUIRE(...) IB_THREAD_SAFETY_ATTRIBUTE__(acquire_capability(__VA_ARGS__))
#define IB_ACQUIRE_SHARED(...) IB_THREAD_SAFETY_ATTRIBUTE__(acquire_shared_capability(__VA_ARGS__))
#define IB_RELEASE(...) IB_THREAD_SAFETY_ATTRIBUTE__(release_capability(__VA_ARGS__))
#define IB_RELEASE_SHARED(...) IB_THREAD_SAFETY_ATTRIBUTE__(release_shared_capability(__VA_ARGS__))
#define IB_RELEASE_GENERIC(...) IB_THREAD_SAFETY_ATTRIBUTE__(release_generic_capability(__VA_ARGS__))
#define IB_TRY_ACQUIRE(...) IB_THREAD_SAFETY_ATTRIBUTE__(try_acquire_capability(__VA_ARGS__))
#define IB_TRY_ACQUIRE_SHARED(...) IB_THREAD_SAFETY_ATTRIBUTE__(try_acquire_shared_capability(__VA_ARGS__))

#define IB_EXCLUDES(...) IB_THREAD_SAFETY_ATTRIBUTE__(locks_excluded(__VA_ARGS__))
#define IB_ASSERT_CAPABILITY(...) IB_THREAD_SAFETY_ATTRIBUTE__(assert_capability(__VA_ARGS__))
#define IB_ASSERT_SHARED_CAPABILITY(...) IB_THREAD_SAFETY_ATTRIBUTE__(assert_shared_capability(__VA_ARGS__))
#define IB_RETURN_CAPABILITY(...) IB_THREAD_SAFETY_ATTRIBUTE__(lock_returned(__VA_ARGS__))
#define IB_NO_THREAD_SAFETY_ANALYSIS IB_THREAD_SAFETY_ATTRIBUTE__(no_thread_safety_analysis)

// MARK: lifetime safety

// safe-c's escape hatch for low-level code that has to use raw pointers and pointer arithmetic
#ifdef __SAFE_CXX__
#define IB_UNSAFE __unsafe
#else
#define IB_UNSAFE
#endif

// clang's lifetime safety analysis, enabled with -Wlifetime-safety. the attributes are part of a type's or
// function's interface and belong in the header, next to the declaration they describe. other compilers erase them.
#if COMPILER(CLANG)
#define IB_GSL_POINTER [[gsl::Pointer]]
#define IB_GSL_OWNER [[gsl::Owner]]
#else
#define IB_GSL_POINTER
#define IB_GSL_OWNER
#endif

#if COMPILER(CLANG)
#if __has_attribute(lifetimebound)
#define IB_LIFETIMEBOUND [[clang::lifetimebound]]
#else
#define IB_LIFETIMEBOUND
#endif

#if __has_attribute(noescape)
#define IB_NOESCAPE [[clang::noescape]]
#else
#define IB_NOESCAPE
#endif

#if __has_attribute(lifetime_capture_by)
#define IB_LIFETIME_CAPTURE_BY(...) [[clang::lifetime_capture_by(__VA_ARGS__)]]
#else
#define IB_LIFETIME_CAPTURE_BY(...)
#endif

#if __has_attribute(lifetime_capture_by_this)
#define IB_LIFETIME_CAPTURE_BY_THIS [[clang::lifetime_capture_by_this]]
#else
#define IB_LIFETIME_CAPTURE_BY_THIS
#endif

#if __has_attribute(lifetime_capture_by_global)
#define IB_LIFETIME_CAPTURE_BY_GLOBAL [[clang::lifetime_capture_by_global]]
#else
#define IB_LIFETIME_CAPTURE_BY_GLOBAL
#endif

#if __has_attribute(lifetime_capture_by_unknown)
#define IB_LIFETIME_CAPTURE_BY_UNKNOWN [[clang::lifetime_capture_by_unknown]]
#else
#define IB_LIFETIME_CAPTURE_BY_UNKNOWN
#endif
#else
#define IB_LIFETIMEBOUND
#define IB_NOESCAPE
#define IB_LIFETIME_CAPTURE_BY(...)
#define IB_LIFETIME_CAPTURE_BY_THIS
#define IB_LIFETIME_CAPTURE_BY_GLOBAL
#define IB_LIFETIME_CAPTURE_BY_UNKNOWN
#endif

// MARK: inlining

// for functions that recurse: what is not inlined into them does not take a part of the stack for each level, and
// neither do wrappers that have no frame of their own

#if COMPILER(MSVC) || COMPILER(CLANG_CL)
#define IB_NOINLINE __declspec(noinline)
#else
#define IB_NOINLINE [[gnu::noinline]]
#endif

#if COMPILER(CLANG)
#define IB_ALWAYS_INLINE [[clang::always_inline]]
#elif COMPILER(GCC)
#define IB_ALWAYS_INLINE [[gnu::always_inline]] inline
#else
// MSVC warns about each call that it does not inline, with link time optimization also where it can't
#define IB_ALWAYS_INLINE
#endif

// MARK: nullability

// clang's nullability annotations, at the raw pointer boundaries. the annotations are a contract: a pointer
// marked nonnull may be assumed not to be null, one marked nullable has to be checked before it is used. other
// compilers erase them.
#if COMPILER(CLANG)
#define IB_NONNULL                                      \
    IB_WARNING_PUSH                                     \
    IB_WARNING_DISABLE_CLANG("-Wnullability-extension") \
    _Nonnull IB_WARNING_POP
#define IB_NULLABLE                                     \
    IB_WARNING_PUSH                                     \
    IB_WARNING_DISABLE_CLANG("-Wnullability-extension") \
    _Nullable IB_WARNING_POP
#else
#define IB_NONNULL
#define IB_NULLABLE
#endif

// MARK: utils

#define IB_DISCARD(expr) (static_cast<void>(expr))

// deleted functions can carry a reason in C++26 (P2573), MSVC does not support it yet
#if defined(__cpp_deleted_function) && __cpp_deleted_function >= 202403L
#define IB_DECL_DELETE(reason) delete (reason)
#else
#define IB_DECL_DELETE(reason) delete
#endif

#if COMPILER(CLANG)
#define IB_UNREACHABLE() __builtin_unreachable()
#elif COMPILER(GCC)
#define IB_UNREACHABLE() __builtin_unreachable()
#elif COMPILER(MSVC)
#define IB_UNREACHABLE() __assume(false)
#endif

// printf style format checking of a function's own format/varargs pair, both indices count from 1 and the
// implicit this of a member function counts too. goes in front of the return type
#if COMPILER(CLANG)
#define IB_FORMAT_PRINTF(format_index, first_argument_index) \
    __attribute__((format(printf, format_index, first_argument_index)))
#elif COMPILER(GCC)
// gnu_printf: on mingw gcc reads plain printf as the msvcrt dialect (no %z), the c++ runtime formats the c99 way
#define IB_FORMAT_PRINTF(format_index, first_argument_index) \
    __attribute__((format(gnu_printf, format_index, first_argument_index)))
#else
#define IB_FORMAT_PRINTF(format_index, first_argument_index)
#endif

// NOLINTEND(cppcoreguidelines-macro-usage)
