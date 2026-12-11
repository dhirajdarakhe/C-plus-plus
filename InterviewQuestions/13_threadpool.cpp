// threadpool.cpp : worker pool with graceful shutdown + futures


// Problem Statement: Thread Pool with Futures and Graceful Shutdown
// Design and implement a fixed-size thread pool in C++17 that runs submitted tasks concurrently on a set of reusable worker threads, 
// returns each task's result through a std::future, and shuts down without losing queued work.
// Creating a new thread for every small task is expensive. A pool creates n threads once and reuses them to process tasks from a shared queue.
// Functional requirements
// Construction: ThreadPool(n) starts n worker threads. The pool cannot be copied.
// Task submission: submit(f, args...) accepts any callable with its arguments and returns a std::future<R>, where R is the callable's return type.
// Exception propagation: if a task throws, the worker survives, and the exception is rethrown when the caller calls future.get().
// Graceful shutdown: shutdown() stops new submissions, finishes all queued tasks, and joins all workers.
// Rejection: calling submit() after shutdown throws std::runtime_error.
// Idempotence: calling shutdown() again is harmless, and the destructor calls it automatically.
// Constraints
// Access to the queue and the stop flag must be thread-safe.
// Idle workers must sleep, not busy-wait.
// Spurious wakeups must be handled.
// Tasks must run outside the lock, so workers can execute in parallel.

#include <condition_variable>
#include <functional>
#include <future>
#include <mutex>
#include <queue>
#include <thread>
#include <vector>
#include <stdexcept>
#include <type_traits>
#include <cstdio>
#include <cassert>

class ThreadPool
{
public:
    explicit ThreadPool(std::size_t n)
    {
        for (std::size_t i = 0; i < n; ++i)
            workers_.emplace_back([this]
                                  { worker_loop(); });
    }
    ThreadPool(const ThreadPool &) = delete;
    ThreadPool &operator=(const ThreadPool &) = delete;
    ~ThreadPool() { shutdown(); }

    template <class F, class... A>
    auto submit(F &&f, A &&...a) -> std::future<std::invoke_result_t<std::decay_t<F>, std::decay_t<A>...>>
    {
        using R = std::invoke_result_t<std::decay_t<F>, std::decay_t<A>...>;
        auto task = std::make_shared<std::packaged_task<R()>>(
            std::bind(std::forward<F>(f), std::forward<A>(a)...));
        std::future<R> fut = task->get_future(); // exceptions thrown by f travel through the future
        {
            std::lock_guard<std::mutex> lk(m_);
            if (stop_)
                throw std::runtime_error("submit on stopped pool");
            q_.emplace([task]
                       { (*task)(); }); // type-erase to void()
        }
        cv_.notify_one(); // notify after unlocking is fine, wakes one worker
        return fut;
    }

    void shutdown()
    { // idempotent
        {
            std::lock_guard<std::mutex> lk(m_);
            stop_ = true;
        }
        cv_.notify_all(); // wake EVERY sleeping worker, not just one
        for (auto &t : workers_)
            if (t.joinable())
                t.join();
    }

private:
    void worker_loop()
    {
        for (;;)
        {
            std::function<void()> job;
            {
                std::unique_lock<std::mutex> lk(m_);
                while (!stop_ && q_.empty()) // predicate loop: spurious wakeups
                    cv_.wait(lk);
                if (stop_ && q_.empty())
                    return; // drain queued work first, then exit
                job = std::move(q_.front());
                q_.pop();
            }
            job(); // run OUTSIDE the lock
        }
    }

    std::vector<std::thread> workers_;
    std::queue<std::function<void()>> q_;
    std::mutex m_;
    std::condition_variable cv_;
    bool stop_ = false;
};

int main()
{
    ThreadPool pool(4);
    std::vector<std::future<long>> fs;
    for (int i = 1; i <= 100; ++i)
        fs.push_back(pool.submit([](int x)
                                 { return (long)x * x; }, i));
    long sum = 0;
    for (auto &f : fs)
        sum += f.get();
    assert(sum == 338350); // sum of squares 1..100

    auto bad = pool.submit([]() -> int
                           { throw std::runtime_error("boom"); });
    bool caught = false;
    try
    {
        bad.get();
    }
    catch (const std::runtime_error &)
    {
        caught = true;
    }
    assert(caught);

    pool.shutdown();
    bool rejected = false;
    try
    {
        pool.submit([]
                    { return 1; });
    }
    catch (const std::runtime_error &)
    {
        rejected = true;
    }
    assert(rejected);
    puts("thread pool OK");
    return 0;
}