#include <iostream>
#include <thread>
#include <mutex>
#include <condition_variable>
using namespace std;

class Semaphore {
private:
    mutex m;                    // protects shared variable 'available'
    condition_variable cv;      // to block/wake threads
    int available;                  // number of available resources
    int capacity;               // maximum number of resources
    
public:
    // Constructor: initialize with a number of permits
    Semaphore(int initialavailable = 2) : available(initialavailable), capacity(initialavailable) {}

    // Wait (P operation): decrease available if < capacity, otherwise wait
    void wait() {
        unique_lock<mutex> lock(m);
        cout<<" wait "<< available << endl;
        cv.wait(lock, [&]() { return available > 0; }); // wait until available > 0
        available--; // occupy one resource
        cv.notify_all();    
    }

    // Signal (V operation): increase available and notify one waiting thread
    void signal() {
        unique_lock<mutex> lock(m);
        cv.wait(lock, [&]() { return available < capacity; }); // wait until available > 0
        available++;              // release resource
        cv.notify_all();     
    }
};



Semaphore sem; // allow only 2 threads to run at a time

void worker(int id) {
    sem.wait();  // try to enter (may block if limit reached)
    cout << "Thread " << id << " is running\n";

    this_thread::sleep_for(chrono::seconds(2)); // simulate work

    cout << "Thread " << id << " finished\n";
    sem.signal(); // release one spot
}

int main() {
    thread t1(worker, 1);
    thread t2(worker, 2);
    thread t3(worker, 3);
    thread t4(worker, 4);

    t1.join();
    t2.join();
    t3.join();
    t4.join();

    return 0;
}

/*
🧩 Output Example

(Only 2 threads run at once because we initialized Semaphore(2))

Thread 1 is running
Thread 2 is running
Thread 1 finished
Thread 3 is running
Thread 2 finished
Thread 4 is running
Thread 3 finished
Thread 4 finished

*/