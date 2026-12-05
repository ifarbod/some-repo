// SPDX-FileCopyrightText: 2026 iFarbod
//
// SPDX-License-Identifier: LicenseRef-Proprietary

#include "ib/app/clap.hpp"

#include "ib/test/test.hpp"

namespace ib::app::test
{

// add test for Clap
IB_TEST(clap)
{
    auto clap = Clap{"clap_test"};
    clap.flag("help", "Show help message");
    clap.flag("verbose", "Enable verbose output");
    clap.opt("c:config", "Configuration file", "CONFIG");
    clap.arg("i:input", "Input file", "INPUT...");
    clap.arg("o:output", "Output file", "OUTPUT");

    const Str args[] = {"--verbose", "--output", "output.txt", "-c=config.yaml", "a.txt", "b.txt"};
    clap.parse(args);

    ib::assert_eq(clap.get_flag("help"), Option<bool>{});
    ib::assert_eq(clap.get_flag("verbose"), Option{true});

    ib::assert_eq(clap.get("input"), Option{"a.txt;b.txt"});
    ib::assert_eq(clap.get("output"), Option{"output.txt"});
    ib::assert_eq(clap.get("config"), Option{"config.yaml"});
}

}  // namespace ib::app::test
