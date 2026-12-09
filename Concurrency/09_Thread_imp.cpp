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


/*

No, not with `cv.wait`. The condition variable needs a lock it can **unlock and re-lock**, and `lock_guard` can't do that.

## Why

`cv.wait(lock, pred)` does this internally:

1. Releases the mutex and goes to sleep.
2. Wakes up and re-acquires the mutex.

To do that, `wait` needs to call `unlock()` and `lock()` on the lock object. `std::lock_guard` has neither, so it won't compile:

```cpp
std::lock_guard<std::mutex> lock(m);
cv.wait(lock, [&]{ return ready; });   // compile error
```

`wait` only accepts `std::unique_lock<std::mutex>`.

## Where lock_guard is fine with a CV

**The notifying side.** The thread that sets the flag and calls `notify` doesn't wait, so it doesn't need to unlock mid-way:

```cpp
void producer() {
    {
        std::lock_guard<std::mutex> lock(m);   // OK
        ready = true;
    }                                          // unlocked here
    cv.notify_one();
}

void consumer() {
    std::unique_lock<std::mutex> lock(m);      // must be unique_lock
    cv.wait(lock, []{ return ready; });
}
```

## Summary

| Side | Lock type |
|---|---|
| Waiting (`cv.wait`) | `unique_lock` required |
| Notifying (just modifies data, then `notify`) | `lock_guard` or `unique_lock` both work |

This matches the row in your own table: "Works with condition_variable: lock_guard No, unique_lock Yes."

Bonus: notifying after the lock is released (as in the `producer` above) is slightly more efficient than notifying while holding it, because the woken thread can take the mutex immediately instead of blocking again.

*/