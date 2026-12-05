// SPDX-FileCopyrightText: 2026 iFarbod
//
// SPDX-License-Identifier: LicenseRef-Proprietary

#include "ib/test/test.hpp"
#include "ib/fs.hpp"
#include "ib/env.hpp"

namespace ib::fs::test
{

IB_TEST(read_write)
{
    const auto path_buf = env::temp_dir().join("test_file.txt");

    // create, write
    {
        auto file_res = File::create(path_buf.as_path());
        ib::assert_eq(file_res.is_ok(), true);
        auto file = mem::move(file_res).unwrap();
        static_cast<void>(file.write_str("hello world"));
    }

    // open, read
    {
        auto file_res = File::open(path_buf.as_path());
        ib::assert_eq(file_res.is_ok(), true);
        auto file = mem::move(file_res).unwrap();

        String read_content;
        auto read_res = file.read_to_string(read_content);
        ib::assert_eq(read_res.is_ok(), true);
        ib::assert_eq(read_content.as_str(), Str{"hello world"});
    }
}

}  // namespace ib::fs::test
