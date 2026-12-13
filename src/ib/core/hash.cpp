// SPDX-FileCopyrightText: 2026 iFarbod
//
// SPDX-License-Identifier: LicenseRef-Proprietary

#include "ib/core/hash.hpp"

#include "ib/core/slice.hpp"

namespace ib::hash
{

auto FnvHasher::finish() const -> u64
{
    return m_state;
}

void FnvHasher::write(slice::Slice<const u8> bytes)
{
    for (auto byte : bytes)
    {
        m_state ^= byte;
        m_state *= PRIME;
    }
}

void FnvHasher::write_u8(u8 val)
{
    const auto bytes = Slice{reinterpret_cast<const u8*>(&val), sizeof(val)};
    this->write(bytes);
}

void FnvHasher::write_u16(u16 val)
{
    const auto bytes = Slice{reinterpret_cast<const u8*>(&val), sizeof(val)};
    this->write(bytes);
}

void FnvHasher::write_u32(u32 val)
{
    const auto bytes = Slice{reinterpret_cast<const u8*>(&val), sizeof(val)};
    this->write(bytes);
}

void FnvHasher::write_u64(u64 val)
{
    const auto bytes = Slice{reinterpret_cast<const u8*>(&val), sizeof(val)};
    this->write(bytes);
}

}  // namespace ib::hash
