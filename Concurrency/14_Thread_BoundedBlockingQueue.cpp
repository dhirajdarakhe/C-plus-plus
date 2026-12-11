// 14_Thread_BoundedBlockingQueue.cpp
// Compile: clang++ -std=c++17 -pthread 14_Thread_BoundedBlockingQueue.cpp -o a; ./a

#include <condition_variable>
#include <cstddef>
#include <iostream>
#include <mutex>
#include <queue>
#include <stdexcept>
#include <thread>
#include <vector>

class BoundedBlockingQueue {
private:
    std::queue<int> q_;
    size_t capacity_;
    mutable std::mutex mtx_;
    std::condition_variable not_full_;
    std::condition_variable not_empty_;
    bool closed_{false};

public:
    explicit BoundedBlockingQueue(size_t cap) : capacity_(cap) {
        if (capacity_ == 0) {
            throw std::invalid_argument("capacity must be greater than 0");
        }
    }

    BoundedBlockingQueue(const BoundedBlockingQueue&) = delete;
    BoundedBlockingQueue& operator=(const BoundedBlockingQueue&) = delete;

    void enqueue(int value) {
        std::unique_lock<std::mutex> lock(mtx_);
        not_full_.wait(lock, [this]() { return q_.size() < capacity_; });

        q_.push(value);
        not_empty_.notify_one();
    }

    bool dequeue(int& out) {
        std::unique_lock<std::mutex> lock(mtx_);
        not_empty_.wait(lock, [this]() { return !q_.empty() || closed_; });

        if (q_.empty() && closed_) {
            return false;
        }
        if(q_.empty()) return true;

        out = q_.front();
        q_.pop();
        not_full_.notify_one();
        return true;
    }

    void close() {
        {
            std::lock_guard<std::mutex> lock(mtx_);
            closed_ = true;
        }
        not_empty_.notify_all();
    }

    size_t size() const {
        std::lock_guard<std::mutex> lock(mtx_);
        return q_.size();
    }
};

void producer(BoundedBlockingQueue& bq, int id) {
    for (int val = 5; val > 0; --val) {
        bq.enqueue(id * 100 + val);
    }
}

void consumer(BoundedBlockingQueue& bq) {
    int val = 0;
    while (true) {
        if (!bq.dequeue(val)) break;
    }
}

int main() {
    BoundedBlockingQueue bq(4);

    std::vector<std::thread> producers;
    std::vector<std::thread> consumers;
    producers.reserve(3);
    consumers.reserve(4);

    for (int i = 0; i < 3; ++i) {
        producers.emplace_back(producer, std::ref(bq), i);
    }
    for (int i = 0; i < 4; ++i) {
        consumers.emplace_back(consumer, std::ref(bq));
    }

    for (auto& t : producers) t.join();
    bq.close();
    for (auto& t : consumers) t.join();

    std::cout << "[main] all threads joined, final size=" << bq.size() << '\n';
    return 0;
}