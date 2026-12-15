// SPDX-FileCopyrightText: 2026 iFarbod
//
// SPDX-License-Identifier: LicenseRef-Proprietary

#include "ib/bench.hpp"
#include "ib/sync/mpmc.hpp"

namespace ib::bench::suites
{

// The channel the threads of a run share. It is made once and stays open: every run takes out what it put in.
static auto channel() -> sync::mpmc::Channel<u64>&
{
    constexpr auto CAPACITY = usize{1024};
    static auto instance = sync::mpmc::Channel<u64>::with_capacity(CAPACITY);
    return instance;
}

// One thread sends a value and receives it again: the cost of the channel itself, with nobody to wait for.
static void mpmc_send_recv(State& state)
{
    auto& chan = channel();
    auto next = u64{0};
    for (auto _ : state)
    {
        static_cast<void>(chan.send(next));
        next += 1;

        auto received = chan.recv();
        bench::do_not_optimize(received);
    }
    state.set_items_processed(state.iterations());
}
BENCHMARK(mpmc_send_recv).name("sync/mpmc/send_recv").unit(TimeUnit::Nanosecond);

// Half of the threads send and the other half receive, each for the same number of iterations, so the channel
// is empty again when the run ends. A sender that finds the channel full and a receiver that finds it empty
// yield and try again: the time of an iteration includes that waiting.
//
// The number of threads has to be even. With an odd one the senders and the receivers would not come out even,
// and the side with more of them would wait forever.
static void mpmc_producer_consumer(State& state)
{
    auto& chan = channel();
    if (state.threads() % 2 != 0)
    {
        state.skip_with_error("needs an even number of threads: one receiver for every sender");
        return;
    }

    if (state.thread_index() % 2 == 0)
    {
        auto next = u64{0};
        for (auto _ : state)
        {
            static_cast<void>(chan.send(next));
            next += 1;
        }
    }
    else
    {
        for (auto _ : state)
        {
            auto received = chan.recv();
            bench::do_not_optimize(received);
        }
    }

    // a message is one item, and two iterations: the one that sends it and the one that receives it
    state.set_items_processed(state.iterations() / 2);
}
BENCHMARK(mpmc_producer_consumer).name("sync/mpmc/producer_consumer").threads(2).threads(4).unit(TimeUnit::Nanosecond);

}  // namespace ib::bench::suites
