// SPDX-FileCopyrightText: 2026 iFarbod
//
// SPDX-License-Identifier: LicenseRef-Proprietary

#include "ib/test/gtest.hpp"

#include "ib/fs.hpp"
#include "ib/io/stdio.hpp"
#include "ib/test/test.hpp"
#include "ib/time.hpp"

namespace ib::test
{

enum class Color
{
    Red = 1,
    Green = 2,
    Yellow = 3,
    Blue = 4,
    Magenta = 5,
    Cyan = 6,
    Reset = 7,
};

struct ColoredStr
{
    Str m_str;
    Color m_fg_color;
    bool m_enable_color;

public:
    void fmt(auto& f) const
    {
        if (!m_enable_color)
        {
            f.write_str(m_str);
        }
        else
        {
            f.write_str(fg(m_fg_color));
            f.write_str(m_str);
            f.write_str(fg(Color::Reset));
        }
    }

private:
    auto fg(Color c) const -> Str
    {
        switch (c)
        {
            case Color::Red:
                return "\033[31m";
            case Color::Green:
                return "\033[32m";
            case Color::Yellow:
                return "\033[33m";
            case Color::Blue:
                return "\033[34m";
            case Color::Magenta:
                return "\033[35m";
            case Color::Cyan:
                return "\033[36m";
            case Color::Reset:
                return "\033[39m";
            default:
                return "";
        }
    }

    auto bg(Color c) const -> Str
    {
        switch (c)
        {
            case Color::Red:
                return "\033[41m";
            case Color::Green:
                return "\033[42m";
            case Color::Yellow:
                return "\033[43m";
            case Color::Blue:
                return "\033[44m";
            case Color::Magenta:
                return "\033[45m";
            case Color::Cyan:
                return "\033[46m";
            case Color::Reset:
                return "\033[49m";
            default:
                return "";
        }
    }
};

enum class GTestStat
{
    None,
    Passed,
    Failed,
};

// GTestCase <-> TestFn
struct GTestCase
{
    TestFn m_inn;
    GTestStat m_stat = {};
    time::Duration m_duration = {};

public:
    auto match(Slice<const Str> pats) const -> bool
    {
        if (pats.is_empty())
        {
            return true;
        }
        return pats.iter().any([this](Str pat) { return this->match_imp(pat); });
    }

    auto run(bool use_color) -> bool
    {
        m_stat = GTestStat::None;
        m_duration = {};

        const auto timer = time::Instant::now();
        this->show(use_color);
        const auto passed = m_inn.run();
        m_stat = passed ? GTestStat::Passed : GTestStat::Failed;
        m_duration = timer.elapsed();
        this->show(use_color);
        return passed;
    }

    void show(bool use_color) const
    {
        switch (m_stat)
        {
            case GTestStat::None:
            {
                const auto label = ColoredStr{"[ RUN      ]", Color::Green, use_color};
                io::println("{} {}", label, *this);
                break;
            }
            case GTestStat::Passed:
            {
                const auto label = ColoredStr{"[       OK ]", Color::Green, use_color};
                io::println("{} {} ({} ms)", label, *this, m_duration.as_millis());
                break;
            }
            case GTestStat::Failed:
            {
                const auto label = ColoredStr{"[  FAILED  ]", Color::Red, use_color};
                io::println("{} {} ({} ms)", label, *this, m_duration.as_millis());
                break;
            }
        }
    }

    void fmt(auto& f) const
    {
        const auto mod = m_inn.m_mod;
        const auto fun = m_inn.m_name;
        if (mod.is_empty())
        {
            f.write_fmt("{}", fun);
        }
        else
        {
            f.write_fmt("{}.{}", mod, fun);
        }
    }

private:
    auto match_imp(Str pat) const -> bool
    {
        if (pat.is_empty() || pat == "*")
        {
            return true;
        }

        const auto pat_pos = pat.rfind('.');
        const auto pat_name = pat_pos ? pat[{*pat_pos + 1, $}] : pat;
        if (pat_name.is_empty() || pat_name == "*")
        {
            return true;
        }

        if (pat_name == m_inn.m_name)
        {
            return true;
        }

        return false;
    }
};

// GTestSuite <-> TestMod
struct GTestSuite
{
    const TestMod& m_mod;
    Vec<GTestCase> m_matchs{};

    usize m_run_cnt{};
    usize m_passed_cnt{};
    usize m_failed_cnt{};
    time::Duration m_duration{};

public:
    explicit GTestSuite(const TestMod& mod IB_LIFETIMEBOUND) : m_mod{mod} {}

    auto match(Slice<const Str> pats) const -> bool
    {
        if (pats.is_empty())
        {
            return true;
        }
        return pats.iter().any([this](Str pat) { return this->match_imp(pat); });
    }

    auto filt(Slice<const Str> pats) -> usize
    {
        m_matchs.clear();

        if (!this->match(pats))
        {
            return 0;
        }

        for (auto& test : m_mod.tests())
        {
            auto test_case = GTestCase{test};
            if (!test_case.match(pats))
            {
                continue;
            }
            m_matchs.push(test_case);
        }
        return m_matchs.len();
    }

    void run(bool use_color)
    {
        m_run_cnt = 0;
        m_passed_cnt = 0;
        m_failed_cnt = 0;
        m_duration = {};

        this->on_run_start(use_color);
        const auto timer = time::Instant::now();
        for (auto& test_case : m_matchs.as_mut_slice())
        {
            m_run_cnt += 1;

            const auto passed = test_case.run(use_color);
            if (passed)
            {
                m_passed_cnt += 1;
            }
            else
            {
                m_failed_cnt += 1;
            }
        }
        m_duration = timer.elapsed();
        this->on_run_end(use_color);
    }

    void show_fails(bool use_color) const
    {
        const auto label_failed = ColoredStr{"[  FAILED  ]", Color::Red, use_color};

        for (const auto& test_case : m_matchs.as_slice())
        {
            if (test_case.m_stat == GTestStat::Failed)
            {
                io::println("{} {}", label_failed, test_case);
            }
        }
    }

private:
    auto match_imp(Str pat) const -> bool
    {
        const auto pat_len = pat.len();

        if (pat_len == 0)
        {
            return true;
        }

        const auto suite_name = m_mod.name();

        // A::
        if (pat_len < suite_name.len())
        {
            return pat.ends_with(':') && suite_name.starts_with(pat);
        }

        // A::B
        if (pat_len == suite_name.len())
        {
            return suite_name == pat;
        }

        // A::B.C
        if (pat_len > suite_name.len())
        {
            return pat[suite_name.len()] == '.' && pat.starts_with(suite_name);
        }
        return false;
    }

    void on_run_start(bool use_color) const
    {
        const auto label = ColoredStr{"[----------]", Color::Green, use_color};
        io::println("{} {} tests from {}", label, m_matchs.len(), m_mod.name());
    }

    void on_run_end(bool use_color) const
    {
        const auto label = ColoredStr{"[----------]", Color::Green, use_color};

        const auto test_cnt = m_matchs.len();
        const auto mod_name = m_mod.m_name;
        const auto dur_ms = m_duration.as_millis();
        io::println("{} {} tests from {} ({} ms total)", label, test_cnt, mod_name, dur_ms);
        io::println("");
    }
};

GTestApp::GTestApp() : m_suites{} {}

GTestApp::~GTestApp() = default;

void GTestApp::show_help()
{
    static constexpr char msg[] = "This program contains tests written using IB Test. You can use the\n"
                                  "following command line flags to control its behavior: \n"
                                  "\n"
                                  "Test Selection:\n"
                                  "  --gtest_list_tests\n"
                                  "      List the names of all tests instead of running them.\n"
                                  "  --gtest_filter=POSITIVE_PATTERNS\n"
                                  "      Run only the tests whose name starts with the pattern.";
    io::println(msg);
}

void GTestApp::list(Str path)
{
    if (path.starts_with("xml:"))
    {
        const auto xml_path = path[{4, $}];

        const auto xml_str = GTestApp::list_xml();
        fs::write(xml_path, xml_str.as_bytes()).expect(fmt::Args{"write xml to `{}` failed", xml_path});
        return;
    }

    const auto xml_str = GTestApp::list_xml();
    io::println("{}", xml_str);
}

void GTestApp::filt(Str filter)
{
    auto pats = split_pats(filter);

    m_suites.clear();
    m_case_cnt = 0;
    for (auto& test_mod : test::mods())
    {
        auto suite = GTestSuite{test_mod};
        const auto case_cnt = suite.filt(pats.as_slice());
        if (case_cnt == 0)
        {
            continue;
        }
        m_case_cnt += case_cnt;
        m_suites.push(mem::move(suite));
    }
}

auto GTestApp::run(bool use_color) -> bool
{
    m_run_cnt = 0;
    m_passed_cnt = 0;
    m_failed_cnt = 0;
    m_duration_ms = 0;

    this->on_run_start(use_color);
    const auto timer = time::Instant::now();
    for (auto& suite : m_suites.as_mut_slice())
    {
        suite.run(use_color);
        m_run_cnt += suite.m_run_cnt;
        m_passed_cnt += suite.m_passed_cnt;
        m_failed_cnt += suite.m_failed_cnt;
    }
    m_duration_ms = timer.elapsed().as_millis();
    this->on_run_end(use_color);
    this->show_summary(use_color);

    return m_failed_cnt == 0;
}

auto GTestApp::list_xml() -> String
{
    const auto all_suites = test::mods();
    const auto total_cnt = all_suites.iter().fold(0UZ, [](usize n, auto& s) { return n + s.count(); });

    auto buf = String{};
    auto out = fmt::Formatter(buf);
    out.write_str("<?xml version=\"1.0\" encoding=\"UTF-8\"?>\n");
    out.write_fmt("<testsuites tests=\"{}\" name=\"AllTests\">\n", total_cnt);
    for (auto& suite : all_suites)
    {
        auto tests = suite.tests();
        out.write_fmt("  <testsuite name=\"{}\" tests=\"{}\">\n", suite.name(), tests.len());
        for (auto& test : tests)
        {
            const auto name = test.m_name;
            const auto file = Str::from_cstr(test.m_loc.file);
            const auto line = test.m_loc.line;
            out.write_fmt("    <testcase name=\"{}\" file=\"{}\" line=\"{}\"/>\n", name, file, line);
        }
        out.write_str("  </testsuite>\n");
    }
    out.write_str("</testsuites>\n");
    return buf;
}

auto GTestApp::split_pats(Str filter) -> Vec<Str>
{
    auto find_pos = [](Str s) -> usize
    {
        for (auto p = 0U; p < s.m_len; p++)
        {
            switch (s[p])
            {
                case ';':
                    return p;
                case ':':
                    if (s[p + 1] != ':')
                    {
                        return p;  // pass '::'
                    }
                    p += 1;
                    break;
                default:
                    break;
            }
        }
        return s.m_len;
    };

    auto pats = Vec<Str>{};
    while (!filter.is_empty())
    {
        const auto pos = find_pos(filter);
        pats.push(filter[{0, pos}]);
        filter = filter[{pos + 1, $}];
    }
    return pats;
}

void GTestApp::on_run_start(bool use_color) const
{
    const auto label = ColoredStr{"[==========]", Color::Green, use_color};
    io::println("{} Running {} tests from {} test suites.", label, m_case_cnt, m_suites.len());
}

void GTestApp::on_run_end(bool use_color) const
{
    const auto label = ColoredStr{"[==========]", Color::Green, use_color};
    io::println("{} tests from {} test suites ran. ({} ms total)", label, m_run_cnt, m_suites.len(), m_duration_ms);
}

void GTestApp::show_summary(bool use_color) const
{
    const auto pass_title = ColoredStr{"[  PASSED  ]", Color::Green, use_color};
    const auto fail_title = ColoredStr{"[  FAILED  ]", Color::Red, use_color};

    io::println("{} {} tests.", pass_title, m_passed_cnt);

    if (m_failed_cnt != 0)
    {
        io::println("{} {} tests. listed below:", fail_title, m_failed_cnt);
        for (const auto& suite : m_suites.as_slice())
        {
            suite.show_fails(use_color);
        }
        io::println("");
        io::println("{} FAILED TESTS", fail_title);
    }
}

}  // namespace ib::test
