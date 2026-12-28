// SPDX-FileCopyrightText: 2026 iFarbod
//
// SPDX-License-Identifier: LicenseRef-Proprietary

#pragma once

#include <algorithm>
#include <array>
#include <chrono>
#include <cstdio>
#include <cstdlib>
#include <fstream>
#include <iterator>
#include <string>

/// what the drivers of the C++ libraries share. the same steps as in rust/src/main.rs

template <typename T>
inline void keep(T&& val)
{
    __asm__ volatile("" : : "r,m"(&val) : "memory");
}

/// the median of the batches, in nanoseconds
template <typename F>
double measure(F&& f)
{
    using Clock = std::chrono::steady_clock;
    const auto run = [&](std::uint64_t batch)
    {
        const auto start = Clock::now();
        for (std::uint64_t i = 0; i < batch; ++i)
        {
            auto res = f();
            keep(res);
        }
        return std::chrono::duration<double, std::nano>(Clock::now() - start).count();
    };
    auto batch = std::uint64_t{1};
    while (run(batch) < 10e6)
    {
        batch *= 2;
    }
    std::array<double, 11> times{};
    for (auto& time : times)
    {
        time = run(batch) / double(batch);
    }
    std::sort(times.begin(), times.end());
    return times[5];
}

inline std::string read_file(const char* path)
{
    std::ifstream file(path, std::ios::binary);
    return {std::istreambuf_iterator<char>(file), {}};
}

/// calls `f(text)` for every document of a pack
template <typename F>
void for_each_document(const std::string& pack, F&& f)
{
    for (std::size_t pos = 0; pos < pack.size();)
    {
        std::size_t len = 0;
        for (int i = 0; i < 4; ++i)
        {
            len |= std::size_t(static_cast<unsigned char>(pack[pos + std::size_t(i)])) << (8 * i);
        }
        f(pack.substr(pos + 4, len));
        pos += 4 + len;
    }
}

inline void json_str(std::string& out, const char* text, std::size_t len)
{
    out += '"';
    for (std::size_t i = 0; i < len; ++i)
    {
        const auto c = static_cast<unsigned char>(text[i]);
        if (c < 0x20 || c == 0x7f)
        {
            char buf[8];
            std::snprintf(buf, sizeof(buf), "\\u%04x", c);
            out += buf;
        }
        else
        {
            if (c == '"' || c == '\\')
            {
                out += '\\';
            }
            out += char(c);
        }
    }
    out += '"';
}

inline void json_str(std::string& out, const std::string& text)
{
    json_str(out, text.data(), text.size());
}

inline void scalar(std::string& out, const char* kind, const std::string& text)
{
    out += std::string("[\"") + kind + "\",";
    json_str(out, text);
    out += ']';
}

inline std::string float_text(double val)
{
    char buf[40];
    std::snprintf(buf, sizeof(buf), "%.17g", val);
    return buf;
}

/// `bench(op, text)` returns a negative number for an operation that the library does not have
template <typename Diff, typename Bench>
int drive(int argc, char** argv, Diff&& diff, Bench&& bench)
{
    if (argc == 3 && std::string(argv[1]) == "diff")
    {
        std::string out;
        for_each_document(read_file(argv[2]),
            [&](const std::string& text)
            {
                diff(out, text);
                out += '\n';
            });
        std::fwrite(out.data(), 1, out.size(), stdout);
        return 0;
    }
    if (argc != 4)
    {
        return 2;
    }
    const auto ns = bench(std::string(argv[2]), read_file(argv[3]));
    ns < 0 ? std::puts("none") : std::printf("%.3f\n", ns);
    return 0;
}
