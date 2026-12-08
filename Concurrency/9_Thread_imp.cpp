#include <iostream>
#include <thread>
#include <shared_mutex>
#include <vector>
#include <chrono>

std::shared_mutex rw_lock;   // shared read-write lock
int shared_data = 0;         // shared resource

// Reader function
void reader(int id) {
    for (int i = 0; i < 3; i++) {
        rw_lock.lock_shared();   // readers use shared lock
        std::cout << "Reader " << id << " reads value: " << shared_data << "\n";
        std::this_thread::sleep_for(std::chrono::milliseconds(100));
        rw_lock.unlock_shared();
        std::cout << "Reader " << id << " out" << shared_data << "\n";
        
    }
}

// Writer function
void writer(int id) {
    for (int i = 0; i < 3; i++) {
        rw_lock.lock();   // writers use exclusive lock
        shared_data++;
        std::cout << "Writer " << id << " updates value to: " << shared_data << "\n";
        rw_lock.unlock();
        std::this_thread::sleep_for(std::chrono::milliseconds(150));
    }
}

int main() {
    std::vector<std::thread> threads;

    // Start multiple readers
    for (int i = 1; i <= 3; i++) {
        threads.emplace_back(reader, i);
    }

    // Start one writer
    threads.emplace_back(writer, 1);

    // Join all threads
    for (auto& t : threads) {
        t.join();
    }

    return 0;
}



// https://siddharthchillale.github.io/blog/multithreading_primitives/primitives/