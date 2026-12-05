// SPDX-FileCopyrightText: 2026 iFarbod
//
// SPDX-License-Identifier: LicenseRef-Proprietary

#pragma once

#include "ib/core/num.hpp"

namespace ib::hash
{

struct Hasher
{
    template <typename T>
    void write_any(this auto& self, const T& val)
    {
        if constexpr (requires { val.hash(self); })
        {
            val.hash(self);
        }
        else if (trait::int_<T>)
        {
            if constexpr (sizeof(T) == 1)
            {
                self.write_u8(static_cast<u8>(val));
            }
            else if constexpr (sizeof(T) == 2)
            {
                self.write_u16(static_cast<u16>(val));
            }
            else if constexpr (sizeof(T) == 4)
            {
                self.write_u32(static_cast<u32>(val));
            }
            else if constexpr (sizeof(T) == 8)
            {
                self.write_u64(static_cast<u64>(val));
            }
        }
    }
};

struct FnvHasher : Hasher
{
    static constexpr u64 OFFSET = 0xcbf29ce484222325ULL;
    static constexpr u64 PRIME = 0x100000001b3ULL;
    u64 m_state = OFFSET;

public:
    auto finish() const -> u64;
    void write(slice::Slice<const u8> bytes);

    void write_u8(u8 val);
    void write_u16(u16 val);
    void write_u32(u32 val);
    void write_u64(u64 val);
};

using DefaultHasher = FnvHasher;

}  // namespace ib::hash

namespace ib
{
using hash::DefaultHasher;
}  // namespace ib
