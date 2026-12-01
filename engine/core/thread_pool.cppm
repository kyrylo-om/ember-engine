export module ember.core:thread_pool;

import std;

export namespace ember::core
{

/// Worker threads that run independent pieces of work in parallel.
///
/// Built on `std::execution` (senders and receivers); see `cmake/stdexec.cmake`. The threads
/// start when the pool is created and stop when it is destroyed.
class ThreadPool
{
public:
    /// Starts the worker threads.
    /// @param thread_count Number of worker threads; 0 starts one per hardware thread.
    explicit ThreadPool(std::size_t thread_count = 0);
    ~ThreadPool();

    ThreadPool(const ThreadPool&) = delete;
    ThreadPool& operator=(const ThreadPool&) = delete;
    ThreadPool(ThreadPool&& other) noexcept;
    ThreadPool& operator=(ThreadPool&& other) noexcept;

    /// Calls `work(index)` for every index from 0 to `count - 1` on the worker threads and
    /// returns when all calls have finished. A single call runs on the calling thread. Calls
    /// may run in any order and at the same time, so they must not change data that other
    /// calls use. If a call throws, the
    /// exception is thrown from here after the running calls have finished.
    /// @param count Number of calls.
    /// @param work Function to call with each index.
    void for_each_index(std::size_t count, std::function_ref<void(std::size_t)> work);

    /// Returns the number of worker threads.
    std::size_t thread_count() const;

private:
    class Threads;

    std::unique_ptr<Threads> m_threads;
    std::size_t m_thread_count = 0;
};

} // namespace ember::core
