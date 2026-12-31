// SPDX-FileCopyrightText: 2026 iFarbod
//
// SPDX-License-Identifier: LicenseRef-Proprietary

#include "ib/test/test.hpp"

namespace ib::test
{

static auto unpack_mod_fun(Str type) -> Tuple<Str, Str>
{
    if (type.is_empty())
    {
        return {{}, {}};
    }

    // mod::m_fun
    const auto p = type.rfind(':').unwrap_or(0);

    auto mod_name = p == 0 ? Str{} : type[{0, p - 1}];
    auto fun_name = p == 0 ? type : type[{p + 2, $}];
    if (fun_name[0] == '_')
    {
        fun_name = fun_name[{1, $}];
    }
    return {mod_name, fun_name};
}

auto TestFn::run() const -> bool
{
    if (m_func == nullptr)
    {
        return false;
    }

    try
    {
        m_func();
    }
    catch (...)
    {
        return false;
    }

    return true;
}

TestMod::TestMod(Str name) : m_name{name} {}

TestMod::~TestMod() = default;

TestMod::TestMod(TestMod&&) = default;

TestMod& TestMod::operator=(TestMod&&) = default;

auto TestMod::name() const -> Str
{
    return m_name;
}

auto TestMod::count() const -> usize
{
    return m_tests.len();
}

auto TestMod::tests() const -> Slice<const TestFn>
{
    return m_tests.as_slice();
}

void TestMod::regist(const TestFn& test)
{
    m_tests.push(test);
}

struct TestManager
{
    Vec<TestMod> m_mods{};

public:
    static auto instance() -> TestManager&
    {
        static auto ctx = TestManager{};
        return ctx;
    }

    auto mods() const -> Slice<const TestMod> { return m_mods.as_slice(); }

    auto regist_mod(Str mod) -> TestMod&
    {
        for (auto& m : m_mods.as_mut_slice())
        {
            if (m.m_name == mod)
            {
                return m;
            }
        }

        auto& ret = m_mods.push(TestMod{mod});
        return ret;
    }

    void regist(const TestFn& test)
    {
        auto& mod = this->regist_mod(test.m_mod);
        mod.regist(test);
    }
};

auto mods() -> Slice<const TestMod>
{
    static const auto& ctx = TestManager::instance();
    return ctx.mods();
}

auto regist_test(Str type, Loc loc, void (*fun)()) -> bool
{
    static auto& ctx = TestManager::instance();

    const auto names = unpack_mod_fun(type);
    const auto mod_name = names.get<0>();
    const auto fun_name = names.get<1>();
    ctx.regist(TestFn{mod_name, fun_name, loc, fun});
    return true;
}

}  // namespace ib::test
