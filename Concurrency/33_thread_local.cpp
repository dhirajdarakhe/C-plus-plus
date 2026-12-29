/*

Here is a complete C++ program you can directly add to your notes. It demonstrates the difference between **normal local, static, and thread_local variables** using two threads.

## **1. Complete C++ code**

```cpp

#include <iostream>
#include <thread>
using namespace std;

void worker(string threadName) {

    int normal = 0;             // New copy on every function call
    static int shared = 0;      // One shared copy
    thread_local static int localToThread = 0; // One copy per thread

    normal++;
    shared++;
    localToThread++;

    cout << threadName
         << " | normal = " << normal
         << " | static = " << shared
         << " | thread_local = " << localToThread
         << endl;
}

int main() {

    thread t1([]() {
        worker("T1 - Call 1");
        worker("T1 - Call 2");
        worker("T1 - Call 3");
    });

    thread t2([]() {
        worker("T2 - Call 1");
        worker("T2 - Call 2");
        worker("T2 - Call 3");
    });

    t1.join();
    t2.join();

    return 0;
}

```

**Important:** This is a demonstration of variable lifetime, but `shared` has a data race because multiple threads increment it without synchronization. Its output is therefore undefined. The other two variables are independent.

## **2. Expected behavior**

Assuming we fix synchronization for `shared`, the values will behave like this:

| Thread | Function call | Normal | Static | Thread-local |
| ------ | ------------- | ------ | ------ | ------------ |
| T1     | Call 1        | 1      | 1      | 1            |
| T1     | Call 2        | 1      | 2      | 2            |
| T1     | Call 3        | 1      | 3      | 3            |
| T2     | Call 1        | 1      | 4      | 1            |
| T2     | Call 2        | 1      | 5      | 2            |
| T2     | Call 3        | 1      | 6      | 3            |

The static column assumes T1 runs all three calls before T2, as shown in the table. Actual thread scheduling can interleave calls.

## **3. Difference in memory and lifetime**

**Normal local variable**

One new instance per function call.

T1 Call 1 → normal = 1 (destroyed)

T1 Call 2 → normal = 1 (destroyed)

T1 Call 3 → normal = 1 (destroyed)

**Static variable**

One shared instance across all calls and threads.

T1 → shared = 1, 2, 3

T2 → shared = 4, 5, 6

**Thread-local variable**

One instance per thread, reused across calls.

**Thread 1**

1 → 2 → 3

**Thread 2**

1 → 2 → 3

## **4. Another important code: Same thread vs different threads**

This is a simpler example to understand `thread_local`.

```cpp

#include <iostream>
#include <thread>
using namespace std;

void worker() {
    thread_local int count = 0;

    count++;

    cout << "Thread ID: " << this_thread::get_id()
         << " | Count: " << count << endl;
}

int main() {

    // Main thread calls worker 3 times
    worker();
    worker();
    worker();

    cout << "\nStarting another thread:\n";

    thread t1([]() {
        worker();
        worker();
        worker();
    });

    t1.join();

    return 0;
}

```

**Output (thread IDs vary):**

```plaintext
Main Thread | Count: 1
Main Thread | Count: 2
Main Thread | Count: 3

Starting another thread:

New Thread | Count: 1
New Thread | Count: 2
New Thread | Count: 3
```

Notice that the new thread starts with `count = 1`, even though the main thread already incremented its own count three times.

## **5. Interview revision table**

| Feature                     | Normal local       | Static local    | Thread-local            |
| --------------------------- | ------------------ | --------------- | ----------------------- |
| Copies                      | Per function call  | One shared copy | Per thread              |
| Retains value across calls? | No                 | Yes             | Yes, within same thread |
| Lifetime                    | Function execution | Entire program  | Thread lifetime         |
| Shared across threads?      | No                 | Yes             | No                      |

**Remember these three lines:**

1. `int x = 0;` → New variable on every function call.
2. `static int x = 0;` → One shared variable retained across calls.
3. `thread_local int x = 0;` → One variable per thread, retained across calls by that thread.

*/