// SPDX-FileCopyrightText: 2026 iFarbod
//
// SPDX-License-Identifier: LicenseRef-Proprietary

#pragma once

#include "ib/alloc.hpp"

namespace ib::test
{

struct GTestSuite;

class GTestApp
{
    Vec<GTestSuite> m_suites;
    usize m_case_cnt{};
    usize m_run_cnt{};
    usize m_passed_cnt{};
    usize m_failed_cnt{};
    u64 m_duration_ms{};

public:
    GTestApp();
    ~GTestApp();

    GTestApp(const GTestApp&) = IB_DECL_DELETE("GTestApp owns the test suites");
    GTestApp& operator=(const GTestApp&) = IB_DECL_DELETE("GTestApp owns the test suites");

public:
    static void show_help();
    static void list(Str uri);

    void filt(Str filter);
    auto run(bool color) -> bool;

private:
    static auto split_pats(Str filter) -> Vec<Str>;
    static auto list_xml() -> String;

    void on_run_start(bool use_color) const;
    void on_run_end(bool use_color) const;
    void show_summary(bool use_color) const;
};

}  // namespace ib::test
