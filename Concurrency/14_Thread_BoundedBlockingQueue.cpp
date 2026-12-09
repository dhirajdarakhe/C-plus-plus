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
    std::mutex& dbg_mtx_;
    std::condition_variable not_full_;
    std::condition_variable not_empty_;
    bool closed_{false};

    void log(const char* tag, const std::string& msg) const {
        std::lock_guard<std::mutex> lk(dbg_mtx_);
        std::cout << "[tid=" << std::this_thread::get_id() << "][" << tag << "] "
                  << msg << " (q.size=" << q_.size() << "/" << capacity_
                  << ", closed=" << closed_ << ")\n";
    }

public:
    explicit BoundedBlockingQueue(size_t cap, std::mutex& dbg_mtx)
        : capacity_(cap), dbg_mtx_(dbg_mtx) {
        if (capacity_ == 0) {
            throw std::invalid_argument("capacity must be greater than 0");
        }
    }

    BoundedBlockingQueue(const BoundedBlockingQueue&) = delete;
    BoundedBlockingQueue& operator=(const BoundedBlockingQueue&) = delete;

    bool enqueue(int value) {
        std::unique_lock<std::mutex> lock(mtx_);
        if (q_.size() >= capacity_ && !closed_) {
            log("enqueue", "queue full, waiting on not_full_");
        }

        not_full_.wait(lock, [this]() {
            return closed_ || q_.size() < capacity_;
        });

        if (closed_) {
            log("enqueue", "woke up on closed_, aborting push of " + std::to_string(value));
            return false;
        }

        q_.push(value);
        log("enqueue", "pushed " + std::to_string(value) + ", notifying not_empty_");
        not_empty_.notify_one();
        return true;
    }

    bool dequeue(int& out) {
        std::unique_lock<std::mutex> lock(mtx_);
        if (q_.empty() && !closed_) {
            log("dequeue", "queue empty, waiting on not_empty_");
        }

        not_empty_.wait(lock, [this]() {
            return closed_ || !q_.empty();
        });

        if (q_.empty()) {
            log("dequeue", "closed_ and queue empty, exiting consumer");
            return false;
        }

        out = q_.front();
        q_.pop();
        log("dequeue", "popped " + std::to_string(out) + ", notifying not_full_");
        not_full_.notify_one();
        return true;
    }

    void close() {
        {
            std::lock_guard<std::mutex> lock(mtx_);
            closed_ = true;
            log("close", "setting closed_=true, broadcasting to waiters");
        }
        not_empty_.notify_all();
        not_full_.notify_all();
    }

    size_t size() const {
        std::lock_guard<std::mutex> lock(mtx_);
        return q_.size();
    }
};

int main() {
    std::mutex io_mtx;
    BoundedBlockingQueue bq(4, io_mtx); // small cap=4 makes blocking/waking easy to see

    auto producer = [&](int id) {
        for (int val = 5; val > 0; --val) {
            if (!bq.enqueue(id * 100 + val)) {
                break;
            }
        }
        std::lock_guard<std::mutex> lk(io_mtx);
        std::cout << "[prod " << id << "] enq op is done\n";
    };

    auto consumer = [&](int id) {
        int val = 0;
        while (bq.dequeue(val)) {
            std::lock_guard<std::mutex> lk(io_mtx);
            std::cout << "[cons " << id << "] consumed " << val << '\n';
        }
        std::lock_guard<std::mutex> lk(io_mtx);
        std::cout << "[cons " << id << "] exited cleanly\n";
    };

    std::vector<std::thread> producers;
    std::vector<std::thread> consumers;
    producers.reserve(3);
    consumers.reserve(4);

    for (int i = 0; i < 3; ++i) producers.emplace_back(producer, i);
    for (int i = 0; i < 4; ++i) consumers.emplace_back(consumer, i);

    for (auto& t : producers) t.join();
    bq.close();
    for (auto& t : consumers) t.join();

    std::lock_guard<std::mutex> lk(io_mtx);
    std::cout << "[main] all threads joined, final size=" << bq.size() << '\n';
    return 0;
}