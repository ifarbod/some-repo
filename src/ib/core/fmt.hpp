// SPDX-FileCopyrightText: 2026 iFarbod
//
// SPDX-License-Identifier: LicenseRef-Proprietary

#pragma once

#include "ib/core/fmts.hpp"
#include "ib/core/reflect.hpp"
#include "ib/core/str.hpp"
#include "ib/core/trait.hpp"

namespace ib::fmt
{

class Formatter;

struct Write
{
    struct Impl;
    struct Vtbl
    {
        void (*IB_NONNULL write_str)(void* IB_NONNULL, Str);
    };

    template <typename X>
    static constexpr auto VTBL = Vtbl{
        .write_str = [](void* IB_NONNULL x, Str s) { return reinterpret_cast<X*>(x)->write_str(s); },
    };
};

struct Write::Impl
{
    const Vtbl* IB_NONNULL m_vtbl;
    void* IB_NONNULL m_impl;

public:
    void write_str(Str s) { return (m_vtbl->write_str)(m_impl, s); }
};

struct IB_GSL_POINTER Buf
{
    Slice<char> m_buf;
    usize m_len = 0;

public:
    Buf(Slice<char> buf IB_LIFETIMEBOUND) : m_buf{buf} {}

public:
    auto as_str() const -> Str;
    void truncate(usize new_len);
    void write_str(Str s);
};

struct Debug
{
    static void fmt(bool val, Formatter& f);
    static void fmt(char val, Formatter& f);
    static void fmt(char16_t val, Formatter& f);
    static void fmt(char32_t val, Formatter& f);

    static void fmt(u32 val, Formatter& f);
    static void fmt(u64 val, Formatter& f);

    static void fmt(i32 val, Formatter& f);
    static void fmt(i64 val, Formatter& f);

    static void fmt(f32 val, Formatter& f);
    static void fmt(f64 val, Formatter& f);

    template <trait::uint_ T>
    static void fmt(T val, Formatter& f)
    {
        fmt(u64(val), f);
    }

    template <trait::sint_ T>
    static void fmt(T val, Formatter& f)
    {
        fmt(i64(val), f);
    }

    static void fmt(decltype(nullptr) val, Formatter& f);
    static void fmt(const void* IB_NULLABLE val, Formatter& f);
    static void fmt(const char* IB_NULLABLE val, Formatter& f);

    template <trait::class_ T>
    static void fmt([[maybe_unused]] const T& val, auto& f)
    {
        if constexpr (requires { val.fmt(f); })
        {
            val.fmt(f);
        }
        else
        {
            static_assert(__is_empty(T));
            f.write_fmt("{}()", reflect::type_name<T>());
        }
    }

    template <typename T, usize N>
    static void fmt(const T (&arr)[N], auto& f)
    {
        if constexpr (requires { Str{arr}; })
        {
            Str{arr}.fmt(f);
        }
        else
        {
            Slice{arr}.fmt(f);
        }
    }

    template <trait::enum_ T>
    static void fmt(T val, auto& f)
    {
        using I = __underlying_type(T);
        if constexpr (requires { to_str(val); })
        {
            const auto s = to_str(val);
            f.write_str(s);
        }
        else
        {
            const auto name = reflect::type_name<T>();
            f.write_fmt("{}({})", name, I(val));
        }
    }
};

struct DebugList;
struct DebugSet;
struct DebugMap;
struct DebugTuple;
struct DebugStruct;

class Formatter
{
    Dyn<Write> m_out;
    Spec m_spec = {};
    u16 m_depth = 0;

public:
    explicit Formatter(auto& out) : m_out{out} {}
    ~Formatter() = default;

    Formatter(const Formatter&) = IB_DECL_DELETE("a Formatter borrows its output buffer");
    Formatter& operator=(const Formatter&) = IB_DECL_DELETE("a Formatter borrows its output buffer");

public:
    auto spec() const -> Spec;
    auto type() const -> char;
    auto width() const -> Option<u32>;
    auto precision() const -> Option<u32>;
    auto depth() const -> u32;

public:
    auto write_str(Str s) IB_LIFETIMEBOUND -> Formatter&;
    auto write_char(char c) IB_LIFETIMEBOUND -> Formatter&;
    auto write_pad(char c, usize n) IB_LIFETIMEBOUND -> Formatter&;

    void pad(Str s);
    void pad_num(bool is_neg, Str num_str);

public:
    struct Block;
    auto debug_list() -> DebugList;
    auto debug_set() -> DebugSet;
    auto debug_map() -> DebugMap;

    auto debug_tuple(Str name) -> DebugTuple;
    auto debug_struct(Str name) -> DebugStruct;

public:
    auto write_val(const auto& val) IB_LIFETIMEBOUND -> Formatter&
    {
        if constexpr (requires { val.fmt(*this); })
        {
            val.fmt(*this);
        }
        else if constexpr (requires { val->fmt(*this); })
        {
            val->fmt(*this);
        }
        else
        {
            fmt::Debug::fmt(val, *this);
        }
        return *this;
    }

    auto write_arg(Spec spec, const auto& arg) IB_LIFETIMEBOUND -> Formatter&
    {
        mem::swap(m_spec, spec);
        this->write_val(arg);
        mem::swap(m_spec, spec);
        return *this;
    }

    auto write_fmt(const Fmts& fmts, const auto&... args) IB_LIFETIMEBOUND -> Formatter&
    {
        const auto xargs = Args{fmts, args...};
        xargs.fmt(*this);
        return *this;
    }
};

struct Formatter::Block
{
    Formatter& m_fmt;
    u32 m_fields = 0;

public:
    auto item(Str open) -> Formatter&;
    void finish(Str open, Str end);

    void write_val(const auto& val) { m_fmt.write_val(val); }

    void indent();
};

struct DebugList
{
    Formatter::Block m_blk;

public:
    auto entry(const auto& value) IB_LIFETIMEBOUND -> DebugList&
    {
        m_blk.item("[").write_val(value);
        return *this;
    }

    auto entries(auto&& iter) IB_LIFETIMEBOUND -> DebugList&
    {
        iter.for_each([&](auto&& val) { this->entry(val); });
        return *this;
    }

    void finish() { m_blk.finish("[", "]"); }
};

struct DebugTuple
{
    Formatter::Block m_blk;

public:
    auto field(const auto& value) IB_LIFETIMEBOUND -> DebugTuple&
    {
        m_blk.item("(").write_val(value);
        return *this;
    }

    void finish() { m_blk.finish("(", ")"); }
};

struct DebugSet
{
    Formatter::Block m_blk;

public:
    auto entry(const auto& value) IB_LIFETIMEBOUND -> DebugSet&
    {
        m_blk.item("{").write_val(value);
        return *this;
    }

    auto entries(auto&& iter) IB_LIFETIMEBOUND -> DebugSet&
    {
        iter.for_each([&](auto&& val) { this->entry(val); });
        return *this;
    }

    void finish() { m_blk.finish("{", "}"); }
};

struct DebugMap
{
    Formatter::Block m_blk;

public:
    auto key(Str key) IB_LIFETIMEBOUND -> DebugMap&;

    auto value(const auto& val) IB_LIFETIMEBOUND -> DebugMap&
    {
        m_blk.write_val(val);
        return *this;
    }

    auto entry(Str key, const auto& value) IB_LIFETIMEBOUND -> DebugMap&
    {
        this->key(key);
        this->value(value);
        return *this;
    }

    auto entries(auto&& iter) IB_LIFETIMEBOUND -> DebugMap&
    {
        iter.for_each(
            [&](const auto& item)
            {
                const auto& [k, v] = item;
                this->entry(k, v);
            });
        return *this;
    }

    void finish() { m_blk.finish("{", "}"); }
};

struct DebugStruct
{
    Formatter::Block m_blk;

public:
    auto key(Str key) IB_LIFETIMEBOUND -> DebugStruct&;

    auto value(const auto& value) IB_LIFETIMEBOUND -> DebugStruct&
    {
        m_blk.write_val(value);
        return *this;
    }

    auto field(Str key, const auto& value) IB_LIFETIMEBOUND -> DebugStruct&
    {
        this->key(key);
        this->value(value);
        return *this;
    }

    void finish() { m_blk.finish("{", "}"); }
};

Args::Args(const Fmts& fmts, const auto&... args) : m_fmts{fmts}, m_args{&args...}
{
    static_assert(sizeof...(args) <= MAX_LEN, "fmt::Args: too many arguments, should(<= 16)");

#if !defined(__INTELLISENSE__) && !defined(__clang_analyzer__)
    m_fmt = [](const Args& self, fmt::Formatter& f)
    {
        const auto& self_fmts = self.m_fmts;
        [[maybe_unused]]
        const auto write = [&](usize idx, const auto& val)
        {
            if (idx >= self_fmts.m_len)
            {
                return;
            }
            const auto [fill, spec] = self_fmts.m_vals[idx];
            f.write_str({fill.m_ptr, fill.m_len});
            f.write_arg(spec, val);
        };
        ops::with_indices<sizeof...(args)>(
            [&]<usize... I>()
            {
                // the types are the ones of the arguments, which `m_args` has the addresses of
                (write(I, *static_cast<decltype(&args)>(self.m_args[I])), ...);
            });
        f.write_str({self_fmts.m_tail.m_ptr, self_fmts.m_tail.m_len});
    };
#endif
}

// macro: write!(out, arg...)
void write(auto& out, const fmt::Fmts& fmts, const auto&... args)
{
    if constexpr (requires { out.write_fmt(fmts, args...); })
    {
        out.write_fmt(fmts, args...);
    }
    else
    {
        Formatter{out}.write_fmt(fmts, args...);
    }
}

void writeln(auto& out, const fmt::Fmts& fmts, const auto&... args)
{
    fmt::write(out, fmts, args...);
    out.write_str("\n");
}

}  // namespace ib::fmt
