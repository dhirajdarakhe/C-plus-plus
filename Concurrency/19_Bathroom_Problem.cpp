#include <iostream>
#include <thread>
#include <mutex>
#include <condition_variable>
#include <vector>
#include <chrono>
#include <queue>
#include <string>
using namespace std;

struct Person { ///Users/dhirajdarakhe/CF-LC/Dhirax_thread_in_CPP/DONE/19_Bathroom_Problem.cpp
    string name;
    string party; // "D" or "R"
};

// r[1000s],d[10],d,d,d,d,d,d,d,d,d,d,d,d,d,d,d[200s]

mutex mtx;
condition_variable cv;

int currentCount = 0;
string currentParty = "";
queue<Person*> waitingQueue;

int f(string name) {
    return 4;
    return 1 + (name.length() % 3); // Simulate variable bathroom time
}

void useBathroom(Person* p) {
    {
        unique_lock<mutex> lock(mtx);
        waitingQueue.push(p);

        // Wait until this person is eligible to enter
        cv.wait(lock, [&]() {
            // Must be at the front of the queue
            if (waitingQueue.front() != p)
                return false;
            // Must have capacity
            if (currentCount >= 3)
                return false;
            // Must be empty or same-party
            if (!currentParty.empty() && currentParty != p->party)
                return false;
            return true;
        });

        // This person is now entering
        waitingQueue.pop();
        currentParty = p->party;
        currentCount++;
        cout << p->party << " " << p->name << " ENTERED. (Count=" << currentCount << ")\n";
    }

    // Simulate time in bathroom
    this_thread::sleep_for(chrono::seconds(f(p->name)));

    {
        unique_lock<mutex> lock(mtx);
        currentCount--;
        cout << p->party << " " << p->name << " LEFT. (Count=" << currentCount << ")\n";

        if (currentCount == 0) {
            currentParty = "";
            cout << "Bathroom EMPTY. Next from queue can decide party.\n";
        }
    }
    cv.notify_all(); // Wake up next waiting threads
}

int main() {
    vector<Person> people = {
        {"Alice", "D"}, {"Bob", "D"}, {"Charlie", "D"},
        {"David", "D"}, {"Eve", "D"}, {"Frank", "R"}, {"Grace", "D"}
    };

    vector<thread> threads;
    for (auto& p : people)
        threads.emplace_back(useBathroom, &p);

    for (auto& t : threads)
        t.join();

    cout << "All done.\n";
    return 0;
}


