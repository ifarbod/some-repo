// SPDX-FileCopyrightText: 2026 iFarbod
//
// SPDX-License-Identifier: LicenseRef-Proprietary

#include "ib/fs.hpp"
#include "ib/test/test.hpp"

namespace ib::fs::path::test
{

IB_TEST(file_name)
{
    ib::assert_eq(Path{"/usr/bin"}.file_name(), "bin");
    ib::assert_eq(Path{"tmp/foo.txt"}.file_name(), "foo.txt");

    ib::assert_eq(Path{"foo.txt/."}.file_name(), "");
    ib::assert_eq(Path{"foo.txt/.."}.file_name(), "");
    ib::assert_eq(Path{"foo.txt/.//"}.file_name(), "");
    ib::assert_eq(Path{"/"}.file_name(), "");
}

IB_TEST(file_stem)
{
    ib::assert_eq(Path{"foo.cc"}.file_stem(), "foo");
    ib::assert_eq(Path{"foo.tar.gz"}.file_stem(), "foo.tar");
}

IB_TEST(extension)
{
    ib::assert_eq(Path{"foo.cc"}.extension(), "cc");
    ib::assert_eq(Path{"foo.tar.gz"}.extension(), "gz");
}

IB_TEST(parrent)
{
    ib::assert_eq(Path{"/"}.parent(), Path{""});
    ib::assert_eq(Path{"/foo"}.parent(), Path{"/"});
    ib::assert_eq(Path{"/foo/"}.parent(), Path{"/"});
    ib::assert_eq(Path{"/foo/bar"}.parent(), Path{"/foo"});
    ib::assert_eq(Path{"/foo/bar/"}.parent(), Path{"/foo"});
}

IB_TEST(is_absolute)
{
    ib::assert_eq(Path{"/usr/bin"}.is_absolute(), true);

    ib::assert_eq(Path{"tmp/foo.txt"}.is_absolute(), false);
    ib::assert_eq(Path{"foo.txt/."}.is_absolute(), false);
    ib::assert_eq(Path{"foo.txt/.//"}.is_absolute(), false);
}

IB_TEST(is_relative)
{
    ib::assert_eq(Path{"/usr/bin"}.is_relative(), false);

    ib::assert_eq(Path{"tmp/foo.txt"}.is_relative(), true);
    ib::assert_eq(Path{"foo.txt/."}.is_relative(), true);
    ib::assert_eq(Path{"foo.txt/.//"}.is_relative(), true);
}

IB_TEST(push)
{
    auto p = PathBuf::from_str("tmp");
    p.push(Path{"foo.txt"});
    ib::assert_eq(p.as_str(), "tmp/foo.txt");
}

IB_TEST(pop)
{
    auto p = PathBuf::from_str("tmp/foo.txt");

    p.pop();
    ib::assert_eq(p.as_str(), "tmp");
}

IB_TEST(join)
{
    const auto p = Path{"tmp"};
    ib::assert_eq(p.join("foo.txt").as_str(), "tmp/foo.txt");
}

IB_TEST(set_file_name)
{
    auto p = PathBuf::from_str("tmp/foo.txt");
    p.set_file_name("bar.txt");
    ib::assert_eq(p.as_str(), "tmp/bar.txt");
}

IB_TEST(set_extension)
{
    auto p = PathBuf::from_str("tmp/foo.txt");
    p.set_extension("md");
    ib::assert_eq(p.as_str(), "tmp/foo.md");
}

}  // namespace ib::fs::path::test
