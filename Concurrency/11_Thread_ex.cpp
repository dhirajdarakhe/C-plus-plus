// clang++ -std=c++17 -pthread 11_Thread_ex.cpp -o a; ./a


// clang++ -std=c++17 -pthread 11_Thread_ex.cpp -o a; ./a


// @author :  DhiraxD

#include <iostream>
#include <thread> 
#include <mutex>
#include <condition_variable>
#include <vector>

std::vector<int> taskDone;
std::condition_variable cv;
std::mutex m;

void f_for_task(int turn){


    std::unique_lock<std::mutex> lock(m);
    cv.wait(lock, [&]{ return (turn == 0 || taskDone[turn-1] == 1);});
    // critical sections
    std::this_thread::sleep_for(std::chrono::milliseconds(300));

    // sorting () << task to be performed
    std::cout<<"Hey I am thread_"<< turn<<" doning my task"<<std::endl;
    taskDone[turn] = 1;
    cv.notify_all();

}
/*

# Question

We have 4 threads (T0, T1, T2, T3) using a mutex and a condition variable. 
Each thread must run its task only after the previous thread has finished (T0, then T1, then T2, then T3). 
Suppose the threads start in this order: **T3, T0, T1**. What exactly happens?

The code each thread runs:

```cpp
std::unique_lock<std::mutex> lock(m);
cv.wait(lock, [&]{ return turn == 0 || taskDone[turn-1] == 1; });
// do task
taskDone[turn] = 1;
cv.notify_all();
```

# Steps in correct order

**Step 1: T3 takes the mutex.**
T3 checks its condition: "Is T2 done?" The answer is no. So `cv.wait` does two things at once: it releases the mutex and puts T3 to sleep on the condition variable.

**Step 2: T0 takes the mutex.**
T0 checks its condition. Since `turn == 0`, the condition is true. T0 does not wait. It starts its task while holding the mutex.

**Step 3: T1 arrives while T0 still holds the mutex.**
T1 tries to take the mutex but cannot, because T0 has it. So T1 is blocked on the **mutex**. It has not even reached `cv.wait` yet.

**Step 4: T0 finishes its task.**
T0 sets `taskDone[0] = 1` and calls `notify_all()`. This makes T3 eligible to wake up. But T3 cannot run yet, because it first needs the mutex, and T0 still holds it.

**Step 5: T0 releases the mutex.**
When T0 leaves the function, its lock is released. Now two threads want the mutex: T1 (waiting for the mutex) and T3 (woken up, waiting to get the mutex back). Which one gets it first is **not guaranteed**.

**Step 6: Whoever gets the mutex checks the condition again.**

- If **T1** gets it first: the condition is true (`taskDone[0] == 1`), so T1 runs its task, sets `taskDone[1] = 1`, and notifies. T3 wakes, checks again, sees `taskDone[2]` is still 0, and goes back to sleep.
- If **T3** gets it first: the condition is false (`taskDone[2] == 0`), so T3 goes back to sleep and releases the mutex. Then T1 gets the mutex and runs.

Either way, the result is the same.

**Step 7: The chain continues.**
T2 runs after T1 finishes, then T2's notify lets T3 run last. Final output order: 0, 1, 2, 3.

# Key points to remember

1. `notify_all()` does not run the waiting threads immediately. It only makes them eligible. They still need the mutex.
2. A thread waiting on the **mutex** needs only the mutex to become free. A thread waiting on the **condition variable** needs a notification, and then the mutex.
3. The condition is checked again after every wake-up. This is why we use the version with a condition (predicate). It behaves like:
   ```cpp
   while (!(turn == 0 || taskDone[turn-1] == 1)) {
       cv.wait(lock);
   }
   ```
   This protects against spurious wake-ups and notifications meant for other threads.
4. If a notification happens before a thread starts waiting, it is lost. This is safe here because the thread checks the condition **before** sleeping, and `taskDone` is always changed while holding the mutex.



*/
int main(){
    // t0 - starting ponti
    // t1
    // t2 
    // t3
   
    int n = 4;
    taskDone.resize(n ,0);
    // taskDone[0] = 0;
     // taskDone[1] = 0;
      // taskDone[2] = 0;
       // taskDone[3] = 0;
    
       std::thread t1(f_for_task, 1);
       std::thread t3(f_for_task, 3);
       std::thread t0(f_for_task, 0);
       std::thread t2(f_for_task, 2);


    t1.join();
    t2.join();
    t3.join();
    t0.join();

    
    return 0;
}
