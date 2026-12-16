// SPDX-FileCopyrightText: 2026 iFarbod
//
// SPDX-License-Identifier: LicenseRef-Proprietary

#include "ib/sync/atomic.hpp"
#include "ib/test.hpp"

namespace ib::sync::test
{

// An atomic value is aligned to its size, also where the ABI aligns the plain type to less: 64 bits on 32-bit x86.
static_assert(alignof(Atomic<u8>) == 1);
static_assert(alignof(Atomic<u32>) == 4);
static_assert(alignof(Atomic<u64>) == 8);
static_assert(alignof(Atomic<usize>) == sizeof(usize));
static_assert(sizeof(Atomic<u64>) == 8);

// what a struct does to a member is the same
struct AtomicAfterByte
{
    u8 byte;
    Atomic<u64> word;
};
static_assert(alignof(AtomicAfterByte) == 8);

IB_TEST(atomic_of_64_bits)
{
    auto x = AtomicAfterByte{};
    ib::assert_eq(usize(reinterpret_cast<const char*>(&x.word) - reinterpret_cast<const char*>(&x)) % 8, 0U);

    auto& word = x.word;
    ib::assert_eq(word.load(), 0U);

    word.store(0x1'0000'0001ULL);
    ib::assert_eq(word.load(), 0x1'0000'0001ULL);

    // a carry out of the low half and back
    ib::assert_eq(word.fetch_add(0xFFFF'FFFFULL), 0x1'0000'0001ULL);
    ib::assert_eq(word.load(), 0x2'0000'0000ULL);
    ib::assert_eq(word.fetch_sub(1), 0x2'0000'0000ULL);
    ib::assert_eq(word.load(), 0x1'FFFF'FFFFULL);

    ib::assert_eq(word.exchange(7), 0x1'FFFF'FFFFULL);
    ib::assert_(!word.compare_exchange(8, 9, Ordering::SeqCst, Ordering::SeqCst), "the value is 7 and not 8");
    ib::assert_(word.compare_exchange(7, 0xABCD'0000'0000ULL, Ordering::SeqCst, Ordering::SeqCst),
        "the value is 7 and is replaced");
    ib::assert_eq(word.load(), 0xABCD'0000'0000ULL);
}

}  // namespace ib::sync::test
