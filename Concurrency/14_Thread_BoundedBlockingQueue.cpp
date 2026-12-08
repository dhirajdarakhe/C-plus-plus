#include <iostream>
#include <queue>
#include <thread>
#include <mutex>
#include <condition_variable>

class BoundedBlockingQueue
{
private:
    std::queue<int> q;
    int capacity;
    std::mutex mtx;
    std::condition_variable not_full, not_empty;
    int do_exit;

public:
    BoundedBlockingQueue(int cap) : capacity(cap)
    {
        do_exit = 0;
    }

    void enqueue(int element)
    {
        while (1)
        {
            std::unique_lock<std::mutex> lock(mtx);

            // Wait if queue is full
            not_full.wait(lock, [this]()
                          { return q.size() < capacity; });

            q.push(element);
            element--;
            // Notify one waiting thread that queue is not empty anymore
            not_empty.notify_one();
            if (element == 0)
            {
                std::cout << "enq op is done \n";
                return;
            }
        }
    }

    void dequeue()
    {
        while (1)
        {
            std::unique_lock<std::mutex> lock(mtx);

            // Wait if queue is empty
            not_empty.wait(lock, [this]()
                           { return do_exit || !q.empty(); });
            if (do_exit && q.empty())
            {
                not_empty.notify_one();
                return;
            }

            int val = q.front();
            std::cout << val << std::endl;
            q.pop();

            // Notify one waiting thread that queue is not full anymore
            not_full.notify_one();
        }
    }

    int size()
    {
        std::lock_guard<std::mutex> lock(mtx);
        return q.size();
    }
    void run()
    {
        std::thread t(&BoundedBlockingQueue::enqueue, this, 5);
        std::thread tt(&BoundedBlockingQueue::enqueue, this, 5);
        std::thread ttt(&BoundedBlockingQueue::enqueue, this, 5);
        std::thread t1(&BoundedBlockingQueue::dequeue, this);
        std::thread t11(&BoundedBlockingQueue::dequeue, this);
        std::thread t111(&BoundedBlockingQueue::dequeue, this);
        std::thread t1111(&BoundedBlockingQueue::dequeue, this);
        t.join();
        tt.join();
        ttt.join();
        std::unique_lock<std::mutex> lock(mtx);
        do_exit = 1;
        not_empty.notify_one();
        lock.unlock();
        t1.join();
        t11.join();
        t111.join();
        t1111.join();
    }
};
int main()
{
    BoundedBlockingQueue bq(10);
    bq.run();

    // clang++ -std=c++17 -pthread 14_Thread_BoundedBlockingQueue.cpp -o a; ./a
}