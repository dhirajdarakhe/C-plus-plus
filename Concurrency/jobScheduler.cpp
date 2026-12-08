#include <iostream>
#include <vector>
#include <queue>
#include <thread>
#include <mutex>
#include <condition_variable>
#include <map>
#include <set>
#include <functional>


// cmd // clang++ -std=c++14 -pthread jobScheduler.cpp -o a; ./a
// --------------------- Job Definition ---------------------
using Job_ID = int;

struct Job {
    Job_ID id;
    std::function<void()> task;
    std::vector<Job_ID> parents;  // dependencies
};

// --------------------- Job Scheduler ---------------------
class JobScheduler {
private:
    std::map<Job_ID, Job> jobs;           // id → job
    std::map<Job_ID, int> indegree;       // number of dependencies
    std::map<Job_ID, std::vector<Job_ID>> children; // graph

    std::queue<Job_ID> ready;
    std::set<Job_ID> finished;

    std::vector<std::thread> workers;
    std::mutex mtx;
    std::condition_variable cv;

    bool stop = false;
    int total_jobs = 0;

public:
    JobScheduler(const std::vector<Job>& job_list, int num_threads) {
        total_jobs = job_list.size();

        // Build job maps
        for (const auto& j : job_list) {
            jobs[j.id] = j;
            indegree[j.id] = j.parents.size();
            for (auto p : j.parents) {
                children[p].push_back(j.id);
            }
        }

        // Initially push jobs with zero dependencies
        for (const auto& p : indegree) {
            if (p.second == 0)
                ready.push(p.first);
        }

        // Create worker threads
        for (int i = 0; i < num_threads; i++)
            workers.emplace_back(&JobScheduler::worker_loop, this);
    }

    ~JobScheduler() {
        {
            std::lock_guard<std::mutex> lock(mtx);
            stop = true;
        }
        cv.notify_all();

        for (auto& t : workers)
            t.join();
    }

    void run() {
        std::unique_lock<std::mutex> lock(mtx);
        cv.wait(lock, [&]{ return finished.size() == total_jobs; });
        std::cout << "\nAll jobs finished.\n";
    }

private:
    void worker_loop() {
        while (true) {
            Job_ID job_id;

            // 1) Wait for a job
            {
                std::unique_lock<std::mutex> lock(mtx);
                cv.wait(lock, [&]{ return stop || !ready.empty(); });

                if (stop && ready.empty()) 
                    return;

                job_id = ready.front();
                ready.pop();
            }

            // 2) Run job outside lock
            Job& j = jobs[job_id];
            std::cout << "Thread " << std::this_thread::get_id() 
                      << " running Job " << job_id << "\n";
            j.task();

            // 3) Mark completed and unlock dependent jobs
            {
                std::lock_guard<std::mutex> lock(mtx);
                finished.insert(job_id);

                for (Job_ID child : children[job_id]) {
                    indegree[child]--;
                    if (indegree[child] == 0) {
                        ready.push(child);
                    }
                }

                cv.notify_all();
            }
        }
    }
};

// ------------------ Example Job Graph ------------------
int main() {
    // Job 1 & 2 → Job 3 → Job 4

    std::vector<Job> jobs = {
        {1, [](){ std::cout << "Job 1 done\n"; }, {}},
        {2, [](){ std::cout << "Job 2 done\n"; }, {3}},
        {3, [](){ std::cout << "Job 3 done\n"; }, {1}},
        {4, [](){ std::cout << "Job 4 done\n"; }, {2}},
    };

    JobScheduler scheduler(jobs, 2);
    scheduler.run();
    return 0;
}
