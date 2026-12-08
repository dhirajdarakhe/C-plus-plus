// Scoped_vs_Shared_lock.cpp
// clang++ -std=c++17 -pthread Scoped_vs_Shared_lock.cpp -o a; ./a
// @author :  DhiraxD
// @brief  : Demonstration of std::scoped_lock (deadlock-free multiple mutexes)
//           and std::shared_lock (multi-reader/single-writer) in C++
//
// References:
// https://en.cppreference.com/w/cpp/thread/scoped_lock
// https://en.cppreference.com/w/cpp/thread/shared_mutex
// https://en.cppreference.com/w/cpp/thread/shared_lock
// https://en.cppreference.com/w/cpp/thread/unique_lock
//-------------------------------------------------------------------

#include <iostream>
#include <thread>
#include <mutex>
#include <shared_mutex>
#include <vector>
#include <chrono>

// -----------------------------------------------------------
// Example 1: Using std::scoped_lock to avoid deadlock
// -----------------------------------------------------------
std::mutex m1, m2;
int shared_value = 0;

void worker1() {
    for (int i = 0; i < 5; i++) {
        std::scoped_lock lock1(m1, m2); // locks both safely (deadlock-free)
        shared_value++;
        std::cout << "[worker1] incremented value to " << shared_value << std::endl;
    }
}



void worker2() {
    for (int i = 0; i < 5; i++) {
        std::scoped_lock lock2(m2, m1); // same order, no deadlock
        shared_value++;
        std::cout << "[worker2] incremented value to " << shared_value << std::endl;
    }
}

// -----------------------------------------------------------
// Example 2: Using std::shared_lock with std::shared_mutex
// -----------------------------------------------------------
std::shared_mutex smutex;
int shared_data = 0;

// Reader: can run concurrently with other readers
void reader(int id) {
    for (int i = 0; i < 3; i++) {
        std::shared_lock<std::shared_mutex> lock(smutex); // shared access
        std::cout << "[reader " << id << "] sees value: " << shared_data << std::endl;
        std::this_thread::sleep_for(std::chrono::milliseconds(50));
    }
}

// Writer: exclusive access
void writer(int id) {
    for (int i = 0; i < 2; i++) {
        std::unique_lock<std::shared_mutex> lock(smutex); // exclusive access
        shared_data++;
        std::cout << "[writer " << id << "] updated value to: " << shared_data << std::endl;
        std::this_thread::sleep_for(std::chrono::milliseconds(100));
    }
}

// -----------------------------------------------------------
int main() {
    std::cout << "=== Example 1: scoped_lock (deadlock-free multiple mutexes) ===\n";
    {
        std::thread t1(worker1);
        std::thread t2(worker2);
        t1.join();
        t2.join();
        std::cout << "[main] Final value = " << shared_value << std::endl;
    }

    std::cout << "\n=== Example 2: shared_lock + shared_mutex (multi-reader/single-writer) ===\n";
    {
        std::vector<std::thread> threads;
        // Start readers
        for (int i = 0; i < 3; i++)
            threads.emplace_back(reader, i+1);
        // Start writers
        for (int i = 0; i < 2; i++)
            threads.emplace_back(writer, i+1);
        for (auto &t : threads) t.join();
        std::cout << "[main] Final shared_data = " << shared_data << std::endl;
    }

    return 0;
}

/* ------------------------------------------------------------------
🔑 Key Takeaways:

1. std::scoped_lock
   • Can lock multiple mutexes at once, deadlock-free.
   • Use it when a thread must lock more than one resource.
   • C++17 feature, safer than manually ordering locks.

2. std::shared_mutex + std::shared_lock
   • Allows multiple readers (shared access) OR a single writer (exclusive access).
   • std::shared_lock → multiple threads can hold it simultaneously (readers).
   • std::unique_lock → only one writer can hold it, blocking all readers.

--------------------------------------------------------------
Comparison: scoped_lock vs shared_lock

Aspect                  | std::scoped_lock                   | std::shared_lock
------------------------|------------------------------------|-----------------------------------
Purpose                 | Deadlock-free multiple locking     | Multiple readers, single writer
Mutex type              | Works with std::mutex              | Requires std::shared_mutex
Concurrency             | One thread holds all locks         | Many readers OR one writer
Typical use case        | Locking several resources safely   | Read-heavy workloads
C++ Standard            | C++17                              | C++17

✅ Rule of Thumb:
- Use scoped_lock if you need to grab multiple mutexes safely.
- Use shared_lock if your workload is read-heavy and few writers exist.

🔹 Analogy:
- scoped_lock = "Locking two doors at once with one safe key → no deadlock".
- shared_lock = "Library reading room → many can read books, but only one librarian can update them".

------------------------------------------------------------------
*/
