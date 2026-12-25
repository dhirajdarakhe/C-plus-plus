// mutex_examples.cpp
// Demonstrates std::lock_guard, std::unique_lock, and std::scoped_lock
// Compile: g++ -std=c++17 -pthread mutex_examples.cpp -o mutex_examples
// 10_Thread_lock_type.cpp
// Demonstrates std::lock_guard, std::unique_lock, std::scoped_lock, 
// and std::shared_mutex / std::shared_lock in one file
// Compile: clang++ -std=c++17 -pthread 10_Thread_lock_type.cpp -o a; ./a
// @author : DhiraxD


/*

QUESTION

what  happens when     std::lock_guard<std::mutex> guard(m1); // simple RAII lockthis tries to lock but it not avaialble to lock
does it go to sleep state until someone singles
or continiusly check availability


ANSWER 

When Thread 2 tries to lock a mutex that Thread 1 already owns:
1. Thread 2 gets blocked: It cannot acquire the mutex, so it waits.
2. OS scheduler: The OS can put Thread 2 into a waiting state and schedule another runnable thread.
3. Thread 1 unlocks: The mutex becomes available.
4. Wake-up: The OS/runtime wakes an eligible waiting thread.
5. Thread 2 resumes: It gets CPU time and attempts/acquires the mutex.
One important distinction for interviews:

Waking up a thread does not necessarily mean it immediately gets the CPU or the mutex. It must be scheduled and successfully acquire the mutex.

Interview one-liner:

"When a mutex is unavailable, the thread gets blocked instead of busy-waiting. Once the mutex becomes available, 
the OS/runtime wakes a waiting thread, and the scheduler gives it CPU time to resume and acquire the mutex."

*/

#include <iostream>
#include <thread>
#include <mutex>
#include <shared_mutex>
#include <vector>
#include <chrono>
#include <scoped_lock> // C++17

// -----------------------------------------------------------
// Example 1: std::lock_guard
// -----------------------------------------------------------
std::mutex m1;
int counter1 = 0;

void lock_guard_example(int id) {
    std::lock_guard<std::mutex> guard(m1); // simple RAII lock
    counter1++;
    std::cout << " Thread " << id << " incremented counter1 to " << counter1 
              << " using lock_guard\n";
}

// -----------------------------------------------------------
// Example 2: std::unique_lock
// -----------------------------------------------------------
std::mutex m2;
int counter2 = 0;

void unique_lock_example(int id) {
    std::unique_lock<std::mutex> lock(m2); // flexible lock
    counter2++;
    std::cout << "Thread " << id << " incremented counter2 to " << counter2 
              << " using unique_lock\n";

    // unlock early if needed
    lock.unlock();
    std::this_thread::sleep_for(std::chrono::milliseconds(50));

    // can re-lock again
    lock.lock();
    std::cout << "Thread " << id << " re-locked unique_lock\n";
}

// Why do we need unique_lock instead of lock_guard?
// Both manage mutex locking automatically.

// But unique_lock provides more flexibility.

// Feature                  lock_guard       unique_lock
// -----------------------------------------------------
// Automatic locking        Yes              Yes
// Automatic unlocking      Yes              Yes
// Manual unlock            No               Yes
// Lock later (deferred)    No               Yes
// Try locking              No               Yes
// Move ownership           No               Yes
// Works with condition_    No               Yes
// variable
                         

// For interviews, remember:
// - lock_guard: Simple locking. Lock immediately, unlock automatically.
// - unique_lock: Flexible locking. Can lock, unlock, defer locking, and transfer ownership.


// -----------------------------------------------------------
// Example 3: std::scoped_lock with multiple mutexes
// -----------------------------------------------------------
std::mutex m3, m4;
int counter3 = 0;

void scoped_lock_example(int id) {
    std::scoped_lock lock(m3, m4); // locks both safely, avoids deadlock // seuqence does not matter
    counter3++;
    std::cout << "Thread " << id << " incremented counter3 to " << counter3 
              << " using scoped_lock\n";
}


// -----------------------------------------------------------
// Example 4: std::shared_mutex (multiple readers, one writer)
// -----------------------------------------------------------
std::shared_mutex rw_lock;
int shared_data = 0;

void reader(int id) {
    for (int i = 0; i < 2; i++) {
        std::shared_lock<std::shared_mutex> lock(rw_lock); // multiple readers allowed
        std::cout << "Reader " << id << " reads value: " << shared_data << "\n";
        std::this_thread::sleep_for(std::chrono::milliseconds(50));
    }
}

void writer(int id) {
    for (int i = 0; i < 2; i++) {
        std::unique_lock<std::shared_mutex> lock(rw_lock); // exclusive access
        shared_data++;
        std::cout << "Writer " << id << " updates value to: " << shared_data << "\n";
        std::this_thread::sleep_for(std::chrono::milliseconds(80));
    }
}

// -----------------------------------------------------------
// Example 5: Demonstrate scoped_lock (deadlock-free multiple mutexes)
// -----------------------------------------------------------
std::mutex m5, m6;
int shared_value = 0;

void worker1() {
    for (int i = 0; i < 5; i++) {
        std::scoped_lock lock(m5, m6);
        shared_value++;
        std::cout << "[worker1] incremented value to " << shared_value << std::endl;
    }
}

void worker2() {
    for (int i = 0; i < 5; i++) {
        std::scoped_lock lock(m5, m6); // C++17 scoped_lock
        shared_value++;
        std::cout << "[worker2] incremented value to " << shared_value << std::endl;
    }
}

// -----------------------------------------------------------
// Example 6: shared_mutex + shared_lock (multi-reader/single-writer)
// -----------------------------------------------------------
std::shared_mutex smutex;
int shared_data2 = 0;

void reader2(int id) {
    for (int i = 0; i < 3; i++) {
        std::shared_lock<std::shared_mutex> lock(smutex);
        std::cout << "[reader " << id << "] sees value: " << shared_data2 << std::endl;
        std::this_thread::sleep_for(std::chrono::milliseconds(50));
    }
}

void writer2(int id) {
    for (int i = 0; i < 2; i++) {
        std::unique_lock<std::shared_mutex> lock(smutex);
        shared_data2++;
        std::cout << "[writer " << id << "] updated value to: " << shared_data2 << std::endl;
        std::this_thread::sleep_for(std::chrono::milliseconds(100));
    }
}

// -----------------------------------------------------------
// Main: run all examples
// -----------------------------------------------------------
int main() {
    std::cout << "\n=== Example 1: lock_guard ===\n";
    {
        std::vector<std::thread> threads;
        for (int i = 1; i <= 3; i++)
            threads.emplace_back(lock_guard_example, i);
        for (auto &t : threads) t.join();
    }

    std::cout << "\n=== Example 2: unique_lock ===\n";
    {
        std::vector<std::thread> threads;
        for (int i = 1; i <= 2; i++)
            threads.emplace_back(unique_lock_example, i);
        for (auto &t : threads) t.join();
    }

    std::cout << "\n=== Example 3: scoped_lock with multiple mutexes ===\n";
    {
        std::thread t1(scoped_lock_example, 1);
        std::thread t2(scoped_lock_example, 2);
        t1.join();
        t2.join();
    }

    std::cout << "\n=== Example 4: shared_mutex (readers/writer) ===\n";
    {
        std::vector<std::thread> threads;
        for (int i = 1; i <= 3; i++)
            threads.emplace_back(reader, i);
        threads.emplace_back(writer, 1);
        for (auto &t : threads) t.join();
    }

    std::cout << "\n=== Example 5: scoped_lock (deadlock-free multiple mutexes) ===\n";
    {
        std::thread t1(worker1);
        std::thread t2(worker2);
        t1.join();
        t2.join();
        std::cout << "[main] Final shared_value = " << shared_value << std::endl;
    }

    std::cout << "\n=== Example 6: shared_lock + shared_mutex (multi-reader/single-writer) ===\n";
    {
        std::vector<std::thread> threads;
        for (int i = 0; i < 3; i++)
            threads.emplace_back(reader2, i+1);
        for (int i = 0; i < 2; i++)
            threads.emplace_back(writer2, i+1);
        for (auto &t : threads) t.join();
        std::cout << "[main] Final shared_data2 = " << shared_data2 << std::endl;
    }

    std::cout << "\nAll examples finished.\n";
    return 0;
}
