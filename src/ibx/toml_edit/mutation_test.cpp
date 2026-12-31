// SPDX-FileCopyrightText: 2026 iFarbod
//
// SPDX-License-Identifier: LicenseRef-Proprietary

#include "ib/test/test.hpp"
#include "toml/decoder.hpp"
#include "toml_edit/decoder.hpp"
#include "toml_parser/testdata.hpp"

/// broken documents: nothing crashes or leaks, both crates agree on what is valid, and what is valid can be written
/// and read again
namespace ib::toml_edit::test::mutation
{

using toml_parser::testdata::Decoded;

/// xorshift64*, the same documents in each run
struct Rng
{
    u64 state;

public:
    auto next(usize end) -> usize
    {
        state ^= state >> 12;
        state ^= state << 25;
        state ^= state >> 27;
        return usize(((state * 0x2545F4914F6CDD1D) >> 32) % u64(end));
    }
};

static auto live_bytes() -> i64&
{
    static thread_local i64 bytes = 0;
    return bytes;
}

/// counts the bytes that the containers of this thread hold
class LeakCheck
{
    alloc::Hook m_hook{
        .on_allocate = [](void*, mem::Layout layout) { live_bytes() += i64(layout.size); },
        .on_deallocate = [](void*, mem::Layout layout) { live_bytes() -= i64(layout.size); },
    };
    const alloc::Hook* m_prev;

public:
    LeakCheck() : m_prev{alloc::set_hook(&m_hook)} {}

    ~LeakCheck() { alloc::set_hook(m_prev); }
};

static void check(Str input)
{
    if (const auto error = str::validate_utf8(input.as_bytes()))
    {
        ib::assert_eq(toml::from_slice<toml::Table>(input.as_bytes()).is_err(), true);
        return;
    }

    const auto edit = DocumentMut::from_str(input);
    const auto table = toml::from_str<toml::Table>(input);
    ib::assert_(edit.is_ok() == table.is_ok(), "toml_edit: {}, toml: {}, for:\n{}", edit.is_ok(), table.is_ok(), input);
    if (edit.is_err())
    {
        const auto span = edit.as_err()->span();
        ib::assert_(span && span->m_start <= span->m_end && span->m_end <= input.len(), "no location for:\n{}", input);
        ib::assert_(!string::format("{}", *edit.as_err()).is_empty(), "no message for:\n{}", input);
        ib::assert_(!string::format("{}", *table.as_err()).is_empty(), "no message for:\n{}", input);
        return;
    }

    const auto expected = test::to_decoded(edit.as_ok()->as_table());
    toml::test::to_decoded(*table.as_ok()).check(expected, input);
    const auto edit_text = edit.as_ok()->to_string();
    test::to_decoded(DocumentMut::from_str(edit_text.as_str()).unwrap().as_table()).check(expected, input);
    const auto toml_text = table.as_ok()->to_string();
    toml::test::to_decoded(toml::from_str<toml::Table>(toml_text.as_str()).unwrap()).check(expected, input);
}

static auto mutate(Rng& rng, Str input, Str other) -> String
{
    static constexpr Str TOKENS[] = {"\"", "'", "\"\"\"", "'''", "[", "]", "[[", "]]", "{", "}", "=", ".", ",", "#",
        "\n", "\r\n", "\r", "\\", "\\u", "_", "-", "+", "0x", "e", "inf", "1979-05-27", "07:32", " ", "\t", "a.b",
        "\u00E9"};
    auto bytes = Vec<u8>{};
    bytes.extend_from_slice(input.as_bytes());
    for (auto i = rng.next(3) + 1; i != 0; --i)
    {
        const auto at = rng.next(bytes.len() + 1);
        const auto insert = [&](Str text)
        {
            for (auto k = usize{0}; k < text.len(); ++k)
            {
                bytes.insert(at + k, text.as_bytes()[k]);
            }
        };
        switch (rng.next(6))
        {
            case 0:
                if (at < bytes.len())
                {
                    bytes[at] = u8(bytes[at] ^ (1U << rng.next(8)));
                }
                break;
            case 1:
                bytes.truncate(at);
                break;
            case 2:
                for (auto k = rng.next(8); k != 0 && at < bytes.len(); --k)
                {
                    bytes.remove(at);
                }
                break;
            case 3:
            {
                // a line of another document
                const auto from = rng.next(other.len() + 1);
                const auto end = from + other[{from, other.len()}].find('\n').unwrap_or(other.len() - from);
                insert(other[{from, end}]);
                break;
            }
            default:
                insert(TOKENS[rng.next(sizeof(TOKENS) / sizeof(Str))]);
                break;
        }
    }
    return String::from(Str::from_utf8(bytes.as_slice()));
}

static void run(u64 seed)
{
    auto docs = Vec<Str>{};
    for (const auto& file : toml_parser::testdata::toml_test())
    {
        // the time of the test is for many documents, not for long ones
        if (file.path.ends_with(".toml") && file.data.len() < 1500)
        {
            docs.push(file.data);
        }
    }
    auto rng = Rng{seed};
    const auto leaks = LeakCheck{};
    for (auto i = usize{0}; i < 4000; ++i)
    {
        const auto input = mutate(rng, docs[rng.next(docs.len())], docs[rng.next(docs.len())]);
        const auto before = live_bytes();
        check(input.as_str());
        ib::assert_(live_bytes() == before, "memory is leaked for:\n{}", input);
    }
}

IB_TEST(seed_1)
{
    run(0x9E3779B97F4A7C15);
}

IB_TEST(seed_2)
{
    run(0xD1B54A32D192ED03);
}

}  // namespace ib::toml_edit::test::mutation
