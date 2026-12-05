// SPDX-FileCopyrightText: 2026 iFarbod
//
// SPDX-License-Identifier: LicenseRef-Proprietary

#include "ib/macros.hpp"

#include "ib/env.hpp"

#include "ib/test/test.hpp"

namespace ib::env::test
{

IB_TEST(var)
{
#if OS(WINDOWS)
    ib::assert_eq(env::var("OS"), "Windows_NT");
#else
    ib::assert_ne(env::var("HOME"), "");
#endif
}

IB_TEST(set_var)
{
    const auto key = Str{"IB_TEST_ENV_VAR"};
    const auto val = Str{"test_value"};

    ib::assert_eq(env::set_var(key, val), true);
    ib::assert_eq(env::var(key), val);

    ib::assert_eq(env::set_var(key, ""), true);
    ib::assert_eq(env::var(key), "");

    ib::assert_eq(env::remove_var(key), true);
    ib::assert_eq(env::var(key), "");
}

IB_TEST(current_dir)
{
    const auto cwd = env::current_dir();
    ib::assert_ne(cwd.as_str(), "");

    ib::assert_eq(env::set_current_dir(*cwd), true);
    ib::assert_eq(env::current_dir().as_str(), cwd.as_str());
}

IB_TEST(home_dir)
{
    const auto home = env::home_dir();
    ib::assert_ne(home.as_str(), "");
}

IB_TEST(current_exe)
{
    const auto exe = env::current_exe();
    ib::assert_ne(exe.as_str(), "");
    ib::assert_eq(exe.as_str().contains("ib-test"), true);
}

}  // namespace ib::env::test
