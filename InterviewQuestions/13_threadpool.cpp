
#include <iostream>
#include <thread>
#include <vector>
#include <queue>
#include <mutex>
#include <condition_variable>
#include <functional>
#include <future>
#include <memory>
#include <stdexcept>

class ThreadPool
{
    std::vector<std::thread> workers;
    std::queue<std::function<void()>> jobs;

    std::mutex m;
    std::condition_variable cv;
    bool stop = false;

    // Worker thread picks and executes jobs.
    void work()
    {
        while (true)
        {
            std::function<void()> job;

            {
                std::unique_lock<std::mutex> lock(m);

                cv.wait(lock, [this]
                        { return stop || !jobs.empty(); });

                // Exit only when stopping and queue is empty.
                if (stop && jobs.empty())
                    return;

                job = std::move(jobs.front());
                jobs.pop();
            }

            // Execute job outside the lock.
            job();
        }
    }

public:
    // Create worker threads.
    ThreadPool(int n)
    {
        if (n <= 0)
            throw std::invalid_argument("Invalid thread count");

        // for (int i = 0; i < n; i++)
        // {
        //     workers.emplace_back([this]
        //                          { work(); });
        // }
        for (int i = 0; i < n; i++)
        {
            workers.emplace_back(&ThreadPool::work, this);
        }
    }

    // Prevent copying.
    ThreadPool(const ThreadPool &) = delete;
    ThreadPool &operator=(const ThreadPool &) = delete;

    // Submit a job and return its future.
    template <class F>
    auto submit(F f)
    {
        using R = decltype(f());

        std::packaged_task<R()> task{f};
        std::future<R> result = task.get_future(); // get this BEFORE moving
        {
            std::lock_guard<std::mutex> lock(m);
            if (stop)
                throw std::runtime_error("pool is stopped");
            jobs.emplace(std::move(task));
        }

        cv.notify_one();

        return result;
    }

    // Stop the pool after completing pending jobs.
    void shutdown()
    {
        {
            std::lock_guard<std::mutex> lock(m);
            stop = true;
        }

        cv.notify_all();

        for (auto &t : workers)
        {
            if (t.joinable())
                t.join();
        }
    }

    // Destructor calls shutdown automatically.
    ~ThreadPool()
    {
        shutdown();
    }
};

int main()
{
    ThreadPool pool(4);

    // Test 1: Normal job returning integer.
    auto f1 = pool.submit([]
                          { return 10 * 10; });

    auto f2 = pool.submit([]
                          { return 20 + 30; });

    std::cout << "Result 1: " << f1.get() << std::endl;
    std::cout << "Result 2: " << f2.get() << std::endl;

    // Test 2: Job returning void.
    auto f3 = pool.submit([]
                          { std::cout << "Hello from worker thread!" << std::endl; });

    f3.get();

    // Test 3: Exception handling.
    auto f4 = pool.submit([]() -> int
                          { throw std::runtime_error("Something went wrong"); });

    try
    {
        f4.get();
    }
    catch (const std::exception &e)
    {
        std::cout << "Exception: " << e.what() << std::endl;
    }

    // Test 4: Shutdown.
    pool.shutdown();

    // Test 5: Reject new jobs after shutdown.
    try
    {
        pool.submit([]
                    { return 100; });
    }
    catch (const std::runtime_error &e)
    {
        std::cout << "Rejected: " << e.what() << std::endl;
    }

    std::cout << "ThreadPool stopped!" << std::endl;

    return 0;
}
