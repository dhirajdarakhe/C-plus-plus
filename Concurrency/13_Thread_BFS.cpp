#include <iostream>
#include <thread>
#include <mutex>
#include <condition_variable>
#include <vector>
#include <queue>
#include <unordered_set>
#include <string>
#include <chrono>

using namespace std;


// clang++ -std=c++17 -pthread 13_Thread_BFS.cpp -o a; ./a
// Dummy HtmlParser class to simulate getting URLs.
// In real use, this would be provided by LeetCode.
class HtmlParser {
public:
    vector<string> getUrls(const string &url) {
        if (url == "google.com") return {"a.com", "b.com"};
        if (url == "a.com") return {"c.com", "d.com"};
        if (url == "b.com") return {"e.com"};
        if (url == "c.com") return {"f.com"};
        return {};
    }
};

// Global shared structures
queue<string> q;                          // BFS queue
unordered_set<string> vis;                // visited set
mutex mtx;                                // mutex for synchronization
condition_variable cv;                    // condition variable
HtmlParser* htmlParser;                   // parser instance

// Worker function for BFS
void executeBFS() {
    while (true) {
        string t;

        {
            unique_lock<mutex> l(mtx);
            // Wait max 1 second for work, then check queue
            cv.wait_for(l, chrono::seconds(1),  [&] { return false; });

/*Final Simple Answer: When the time expires, the thread re-acquires the 
lock and enters the critical section (the code after the $\text{wait\_for}$ call). 
It then uses the lock to safely check the queue and decide to either process work or, 
in your case, exit the worker function.*/

            if (q.empty()){
                cout<<"stopped"<<endl;
                return;
            }
            t = q.front();
            q.pop();
        }

        cout << "Thread " << this_thread::get_id()
             << " visiting: " << t << endl;

        vector<string> urls = htmlParser->getUrls(t);

        for (auto &node : urls) {
            unique_lock<mutex> l(mtx);
            if (!vis.count(node)) {
                vis.insert(node);
                q.push(node);
            }
        }

        cv.notify_all();
    }
}

// Entry wrapper
void runBFSThread() {
    executeBFS();
}

// Main function
int main() {
    htmlParser = new HtmlParser();

    {
        unique_lock<mutex> l(mtx);
        q.push("google.com");   // starting URL
        vis.insert("google.com");
    }

    vector<thread> threads;
    int numThreads = 10;  // spawn 5 worker threads
    for (int i = 0; i < numThreads; i++) {
        threads.push_back(thread(runBFSThread));
    }

    for (auto &t : threads) t.join();

    cout << "Crawling finished." << endl;
    return 0;
}
