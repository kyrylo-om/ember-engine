#include <catch_amalgamated.hpp>

import ember.core;
import std;

using ember::core::ThreadPool;

TEST_CASE("a pool started with 0 threads has one per hardware thread")
{
    const ThreadPool pool{0};

    CHECK(pool.thread_count() >= 1);
}

TEST_CASE("a pool has the requested number of threads")
{
    const ThreadPool pool{3};

    CHECK(pool.thread_count() == 3);
}

TEST_CASE("every index is called exactly once")
{
    const std::size_t count = GENERATE(0, 1, 2, 100);
    ThreadPool pool{4};
    std::vector<std::atomic<int>> calls(count);

    pool.for_each_index(count, [&calls](std::size_t index) { ++calls[index]; });

    for (const std::atomic<int>& call : calls)
    {
        CHECK(call.load() == 1);
    }
}

TEST_CASE("the calls run on the worker threads")
{
    ThreadPool pool{4};
    std::mutex mutex;
    std::set<std::thread::id> threads;

    // Every call waits a little, so the work is spread over several threads.
    pool.for_each_index(64,
                        [&](std::size_t)
                        {
                            std::this_thread::sleep_for(std::chrono::milliseconds{1});
                            const std::scoped_lock lock{mutex};
                            threads.insert(std::this_thread::get_id());
                        });

    CHECK(threads.size() > 1);
    CHECK_FALSE(threads.contains(std::this_thread::get_id()));
}

TEST_CASE("an exception from a call is thrown to the caller")
{
    ThreadPool pool{2};

    CHECK_THROWS_AS(pool.for_each_index(8,
                                        [](std::size_t index)
                                        {
                                            if (index == 5)
                                            {
                                                throw std::runtime_error{"failed"};
                                            }
                                        }),
                    std::runtime_error);
}

TEST_CASE("a moved pool keeps working")
{
    ThreadPool first{2};
    ThreadPool second = std::move(first);
    std::atomic<int> sum{0};

    second.for_each_index(10, [&sum](std::size_t index) { sum += static_cast<int>(index); });

    CHECK(sum.load() == 45);
    CHECK(second.thread_count() == 2);
}
