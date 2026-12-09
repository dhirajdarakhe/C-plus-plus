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
int active = 0;   // threads currently processing a URL

void executeBFS() {
    while (true) {
        string t;
        {
            unique_lock<mutex> l(mtx);

            // Sleep until there is work, or everything is finished
            cv.wait(l, [&] { return !q.empty() || active == 0; });

            if (q.empty()) {          // queue empty AND active == 0 -> done
                cv.notify_all();      // wake other sleepers so they exit too
                return;
            }

            t = q.front();
            q.pop();
            ++active;                 // I am now working
            cout << "a ) Thread " << this_thread::get_id()
                 << " visiting: " << t << " active "<< active << endl;
        }

        vector<string> urls = htmlParser->getUrls(t);   // slow work, outside the lock
       std::this_thread::sleep_for(std::chrono::milliseconds(500));       
    //    std::this_thread::sleep_for(std::chrono::second(1))

        {
            unique_lock<mutex> l(mtx);
            for (auto &node : urls) {
                if (vis.insert(node).second) {          // insert returns false if seen
                    q.push(node);
                }
            }
            --active;                 // I am done
            cout << "b ) Thread " << this_thread::get_id()
                 << " visiting: " << t << " active "<< active << endl;
        }
        cv.notify_all();              // new work may exist, or we may be finished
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
    // not_done = 1;

    vector<thread> threads;
    int numThreads = 10;  // spawn 5 worker threads
    for (int i = 0; i < numThreads; i++) {
        threads.push_back(thread(runBFSThread));
    }

    for (auto &t : threads) t.join();

    cout << "Crawling finished." << endl;
    return 0;
}
