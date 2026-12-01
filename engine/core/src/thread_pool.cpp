module;

// GCC 16 does not ship std::execution yet, so its reference implementation stdexec is used.
// It is included here instead of being wrapped in a module like other libraries: GCC 16
// fails to compile its templates when they are used through a module, so stdexec stays
// private to this file.
#include <exec/static_thread_pool.hpp>
#include <stdexec/execution.hpp>

module ember.core;

import std;

namespace ember::core
{

// Holds the pool of stdexec, which can be neither copied nor moved, so ThreadPool moves the
// pointer to it instead.
class ThreadPool::Threads
{
public:
    explicit Threads(std::uint32_t count) : m_pool{count}
    {
    }

    auto scheduler()
    {
        return m_pool.get_scheduler();
    }

private:
    exec::static_thread_pool m_pool;
};

namespace
{

std::size_t resolve_thread_count(std::size_t requested)
{
    if (requested > 0)
    {
        return requested;
    }
    // hardware_concurrency() returns 0 when the number cannot be determined.
    return std::max<std::size_t>(std::thread::hardware_concurrency(), 1);
}

} // namespace

ThreadPool::ThreadPool(std::size_t thread_count)
    : m_thread_count{resolve_thread_count(thread_count)}
{
    m_threads = std::make_unique<Threads>(static_cast<std::uint32_t>(m_thread_count));
}

ThreadPool::~ThreadPool() = default;
ThreadPool::ThreadPool(ThreadPool&& other) noexcept = default;
ThreadPool& ThreadPool::operator=(ThreadPool&& other) noexcept = default;

void ThreadPool::for_each_index(std::size_t count, std::function_ref<void(std::size_t)> work)
{
    contract_assert(m_threads != nullptr);
    if (count == 0)
    {
        return;
    }
    // A single call gains nothing from another thread, only the cost of the hand-over.
    if (count == 1)
    {
        work(0);
        return;
    }

    auto all_calls = stdexec::schedule(m_threads->scheduler()) |
                     stdexec::bulk(stdexec::par, count, [work](std::size_t index) { work(index); });
    stdexec::sync_wait(std::move(all_calls));
}

std::size_t ThreadPool::thread_count() const
{
    return m_thread_count;
}

} // namespace ember::core
