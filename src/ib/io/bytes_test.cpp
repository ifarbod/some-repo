// SPDX-FileCopyrightText: 2026 iFarbod
//
// SPDX-License-Identifier: LicenseRef-Proprietary

#include "ib/io/bytes.hpp"

#include "ib/test/test.hpp"

namespace ib::io::test
{

IB_TEST(cast_bytes)
{
    const u32 data[2] = {0x01020304U, 0x05060708U};
    const auto bytes = cast_bytes(Slice{data});
    ib::assert_eq(bytes.len(), 2UZ * sizeof(u32));
    // the raw image follows the target's native byte order
#if IB_ENDIAN_BIG
    ib::assert_eq(bytes[0], u8{0x01});
    ib::assert_eq(bytes[4], u8{0x05});
#else
    ib::assert_eq(bytes[0], u8{0x04});
    ib::assert_eq(bytes[4], u8{0x08});
#endif
}

IB_TEST(cast_bytes_mut)
{
    u16 data[2] = {0, 0};
    auto bytes = cast_bytes_mut(Slice{data});
    ib::assert_eq(bytes.len(), 2UZ * sizeof(u16));
    bytes[0] = 0xAB;
    bytes[2] = 0xCD;
#if IB_ENDIAN_BIG
    ib::assert_eq(data[0], u16{0xAB00});
    ib::assert_eq(data[1], u16{0xCD00});
#else
    ib::assert_eq(data[0], u16{0x00AB});
    ib::assert_eq(data[1], u16{0x00CD});
#endif
}

IB_TEST(bytes_of)
{
    const u64 val = 0x1122334455667788ULL;
    const auto bytes = bytes_of(val);
    ib::assert_eq(bytes.len(), sizeof(u64));
#if IB_ENDIAN_BIG
    ib::assert_eq(bytes[0], u8{0x11});
    ib::assert_eq(bytes[7], u8{0x88});
#else
    ib::assert_eq(bytes[0], u8{0x88});
    ib::assert_eq(bytes[7], u8{0x11});
#endif
}

IB_TEST(bytes_of_mut)
{
    u32 val = 0;
    auto bytes = bytes_of_mut(val);
    ib::assert_eq(bytes.len(), sizeof(u32));
    bytes[0] = 0x78;
    bytes[3] = 0x12;
#if IB_ENDIAN_BIG
    ib::assert_eq(val, u32{0x78000012U});
#else
    ib::assert_eq(val, u32{0x12000078U});
#endif
}

}  // namespace ib::io::test
