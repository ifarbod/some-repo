// SPDX-FileCopyrightText: 2026 iFarbod
//
// SPDX-License-Identifier: LicenseRef-Proprietary

#include "ib/collections/btree_map.hpp"
#include "ib/collections/index_map.hpp"
#include "ib/serde/json.hpp"
#include "ib/test/test.hpp"

namespace ib::collections::test
{

/// the keys of a map in iteration order, separated by spaces
static auto keys_of(const auto& map) -> String
{
    auto res = String{};
    map.iter().for_each([&](const auto& kv) { fmt::write(res, "{} ", kv.template get<0>()); });
    return res;
}

struct Rng
{
    u64 m_state;

public:
    auto next(u64 end) -> u64
    {
        m_state ^= m_state << 13;
        m_state ^= m_state >> 7;
        m_state ^= m_state << 17;
        return m_state % end;
    }
};

/// the behavior that both maps have in common
template <template <typename, typename> typename M>
static void test_common()
{
    auto m = M<String, String>{};
    ib::assert_eq(m.is_empty(), true);
    ib::assert_eq(m.get("a").is_none(), true);

    ib::assert_eq(m.insert(String::from("b"), String::from("1")).is_none(), true);
    ib::assert_eq(m.insert(String::from("a"), String::from("2")).is_none(), true);
    ib::assert_eq(m.insert(String::from("b"), String::from("3")), Option{String::from("1")});
    ib::assert_eq(m.len(), 2U);
    ib::assert_eq(m.get("b").unwrap(), "3");
    ib::assert_eq(m.contains_key(Str{"a"}), true);
    ib::assert_eq(m.contains_key("c"), false);

    m.get_mut("a").unwrap().push_str("!");
    ib::assert_eq(m.get("a").unwrap(), "2!");

    // entries
    ib::assert_eq(m.entry(String::from("a")).is_occupied(), true);
    m.entry(String::from("a")).or_insert(String::from("x")).push_str("?");
    ib::assert_eq(m.get("a").unwrap(), "2!?");
    m.entry(String::from("c")).or_insert_with([] { return String::from("new"); }).push_str("er");
    ib::assert_eq(m.get("c").unwrap(), "newer");
    m.entry(String::from("c")).and_modify([](String& s) { s.clear(); }).or_insert(String{});
    ib::assert_eq(m.get("c").unwrap(), "");
    ib::assert_eq(m.entry(String::from("c")).remove(), "");
    ib::assert_eq(m.contains_key("c"), false);
    ib::assert_eq(m.len(), 2U);

    // a clone is independent
    auto n = m.clone();
    ib::assert_(n == m, "the clone differs");
    n.get_mut("a").unwrap().push_str("x");
    ib::assert_(!(n == m), "the clone shares its values");
    ib::assert_eq(m.get("a").unwrap(), "2!?");

    // a map that was moved from is empty, and can be used
    auto moved = mem::move(n);
    ib::assert_eq(moved.len(), 2U);
    ib::assert_eq(n.len(), 0U);
    n.insert(String::from("z"), String{});
    ib::assert_eq(n.len(), 1U);

    m.clear();
    ib::assert_eq(m.is_empty(), true);
    ib::assert_eq(m.get("a").is_none(), true);
}

IB_TEST(index_map_common)
{
    test_common<IndexMap>();
}

IB_TEST(btree_map_common)
{
    test_common<BTreeMap>();
}

IB_TEST(index_map_order)
{
    auto m = IndexMap<String, i32>{};
    for (const auto c : Str{"kjihgfedcba"}.as_bytes())
    {
        m.insert(String::from(Str{reinterpret_cast<const char*>(&c), 1}), c);
    }
    ib::assert_eq(keys_of(m), "k j i h g f e d c b a ");

    // replacing does not move an entry
    m.insert(String::from("i"), 0);
    ib::assert_eq(keys_of(m), "k j i h g f e d c b a ");
    ib::assert_eq(m.get_index_of("i"), Option<usize>{2U});

    ib::assert_eq(m.shift_remove("j").is_some(), true);
    ib::assert_eq(keys_of(m), "k i h g f e d c b a ");
    ib::assert_eq(m.swap_remove("i").is_some(), true);
    ib::assert_eq(keys_of(m), "k a h g f e d c b ");
    ib::assert_eq(m.swap_remove("b").is_some(), true);
    ib::assert_eq(keys_of(m), "k a h g f e d c ");

    m.retain([](const String& k, i32&) { return k != Str{"g"}; });
    ib::assert_eq(keys_of(m), "k a h f e d c ");

    m.sort_keys();
    ib::assert_eq(keys_of(m), "a c d e f h k ");
    ib::assert_eq(m.get_index_of("h"), Option<usize>{5U});
}

IB_TEST(index_map_sort_stable)
{
    auto m = IndexMap<u32, String>{};
    for (auto i = 0U; i < 100; ++i)
    {
        m.insert(i, String::from("v"));
    }
    m.sort_by([](u32 a, const String&, u32 b, const String&) { return i32(a % 3) - i32(b % 3); });

    auto prev = Option<u32>{};
    m.iter().for_each(
        [&](const auto& kv)
        {
            if (prev)
            {
                ib::assert_(*prev % 3 < kv.template get<0>() % 3 ||
                                (*prev % 3 == kv.template get<0>() % 3 && *prev < kv.template get<0>()),
                    "not stable");
            }
            prev = kv.template get<0>();
            ib::assert_eq(m.get(kv.template get<0>()).unwrap(), "v");
        });
}

IB_TEST(btree_map_order)
{
    auto m = BTreeMap<String, i32>{};
    static constexpr const char* KEYS[] = {"b", "a", "ab", "", "B", "\xC3\xA4", "aa"};
    for (const auto s : KEYS)
    {
        m.insert(String::from(s), 0);
    }
    // bytewise
    ib::assert_eq(keys_of(m), " B a aa ab b \xC3\xA4 ");
}

/// compares a map with a plain array that is indexed by the key
template <typename M>
static void test_model(u64 seed)
{
    static constexpr u32 KEYS = 1500;
    auto rng = Rng{seed};
    auto model = Vec<i32>{};
    model.resize(KEYS, -1);
    auto len = usize{0};
    auto m = M{};

    for (auto step = 0; step < 30000; ++step)
    {
        const auto key = u32(rng.next(KEYS));
        const auto val = i32(rng.next(1000));
        // grow at first, shrink later on
        if (const auto is_insert = rng.next(10) < (step < 15000 ? 7U : 3U); is_insert)
        {
            const auto old = m.insert(key, val);
            ib::assert_eq(old, model[key] < 0 ? Option<i32>{} : Option<i32>{model[key]});
            len += model[key] < 0 ? 1U : 0U;
            model[key] = val;
        }
        else
        {
            auto old = Option<i32>{};
            if constexpr (requires { m.remove(key); })
            {
                old = m.remove(key);
            }
            else
            {
                old = val % 2 == 0 ? m.shift_remove(key) : m.swap_remove(key);
            }
            ib::assert_eq(old, model[key] < 0 ? Option<i32>{} : Option<i32>{model[key]});
            len -= model[key] < 0 ? 0U : 1U;
            model[key] = -1;
        }
        ib::assert_eq(m.len(), len);
    }

    for (auto key = 0U; key < KEYS; ++key)
    {
        ib::assert_eq(m.get(key).to_owned(), model[key] < 0 ? Option<i32>{} : Option<i32>{model[key]});
    }

    // both directions yield every entry once
    auto fwd = m.iter();
    auto cnt = usize{0};
    auto sum = u64{0};
    while (auto kv = fwd.next())
    {
        ib::assert_eq(kv->template get<1>(), model[kv->template get<0>()]);
        sum += kv->template get<0>();
        cnt += 1;
    }
    ib::assert_eq(cnt, len);
    auto bwd = m.iter();
    while (auto kv = bwd.next_back())
    {
        sum -= kv->template get<0>();
        cnt -= 1;
    }
    ib::assert_eq(cnt, 0U);
    ib::assert_eq(sum, 0U);
}

IB_TEST(index_map_model)
{
    test_model<IndexMap<u32, i32>>(1);
    test_model<IndexMap<u32, i32>>(2);
}

IB_TEST(btree_map_model)
{
    test_model<BTreeMap<u32, i32>>(3);
    test_model<BTreeMap<u32, i32>>(4);
}

IB_TEST(btree_map_sorted)
{
    // ascending, descending and scattered insertion
    for (auto mode = 0U; mode < 3; ++mode)
    {
        auto m = BTreeMap<u32, u32>{};
        for (auto i = 0U; i < 1000; ++i)
        {
            const auto key = mode == 0 ? i : mode == 1 ? 999 - i : i * 387 % 1000;
            m.insert(key, i);
        }
        ib::assert_eq(m.len(), 1000U);

        auto it = m.iter();
        for (auto i = 0U; i < 1000; ++i)
        {
            ib::assert_eq(it.next()->get<0>(), i);
        }
        m.retain([](u32 k, u32&) { return k % 100 == 7; });
        ib::assert_eq(keys_of(m), "7 107 207 307 407 507 607 707 807 907 ");
    }
}

IB_TEST(json)
{
    using serde::json::Deserializer;

    auto des = Deserializer::from_str("{\"b\": 1, \"a\": 2}");
    const auto m = des.deserialize_any<IndexMap<String, i32>>().unwrap();
    ib::assert_eq(serde::json::to_string(m), "{\"b\": 1, \"a\": 2}");

    des = Deserializer::from_str("{\"b\": 1, \"a\": 2}");
    const auto n = des.deserialize_any<BTreeMap<String, i32>>().unwrap();
    ib::assert_eq(serde::json::to_string(n), "{\"a\": 2, \"b\": 1}");
}

}  // namespace ib::collections::test
