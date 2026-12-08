#include <thread>
#include <set>
#include <iostream>
#include <map>
#include <string>
#include <chrono>
#include <utility>
#include <mutex>
#include <condition_variable>
// #include <bits/stdc++.h>
using namespace std;

// cmd clang++ std=c++14 -pthread thread_toposort.cpp -a a; ./a

using JobId = int;

struct Job{
    JobId id;
    function<void()> task;
    vector<JobId> parents; // dependencies
};
class JobScheduler {
    private:
    mutex mtx;
    condition_variable cv;

    queue<JobId> ready;
    set<JobId> finished;
    int no_jobs;

    vector<int> indegree;
    vector<vector<int>> childs;

    vector<Job> id_task;


    vector<thread> threads;

    public:
    JobScheduler(vector<Job> jobs, int no_threads){
    
        int n = jobs.size();
        no_jobs = n;

        indegree.resize(n+5);
        childs.resize(n+5);
        id_task.resize(n+5);

        for(auto j : jobs){

            id_task[j.id] = j;

            indegree[j.id] = j.parents.size();


            for(auto ch : j.parents){
                childs[ch].push_back(j.id);
            }
        }

        for(int i = 1; i <= n; ++i){
            if(indegree[i] == 0){
                ready.push(i);
            }
        }
 
        for(int i = 0; i < 5; ++i){
           threads.emplace_back(&JobScheduler::worker, this);
        }
    }

    void worker(){
       while(1){
            JobId id;
            {
                unique_lock<mutex> lock(mtx);
                cv.wait(lock, [&](){
                return (finished.size() == no_jobs || !ready.empty());
                });
                if(finished.size() == no_jobs && ready.empty()){
                    cout<<"done"<<endl;
                    return;
                }
                id = ready.front();
                ready.pop();
            }

            id_task[id].task();

            {
                unique_lock<mutex> lock(mtx);
                finished.insert(id);
                for(auto ch :  childs[id]){
                    indegree[ch]--;
                    if(indegree[ch] == 0){
                        ready.push(ch);
                    }
                }
                cv.notify_all();
            }
       }

    }
    ~JobScheduler() {
        for (auto& t : threads)
            t.join();
    }

};
int main(){
    // vector<Job> jobs = {
    //     {1, 
    //     [](){ 
    //         this_thread::sleep_for(std::chrono::seconds(2));
    //         cout<<"Task1 is done "<<endl;
    //     },
    //     {}
    //    },
    //    {2,[](){
    //     std::this_thread::sleep_for(std::chrono::seconds(2));
    //     cout<<"Task2 is done "<<endl;
    //    },
    //    {1}
    //   },
    //   {
    //     3,
    //     [](){
    //         std::this_thread::sleep_for(std::chrono::seconds(2));
    //         cout<<"Task3 is done "<<endl;
    //     },
    //     {2}
    //   },
    //   {
    //     4,
    //     [](){
    //         std::this_thread::sleep_for(std::chrono::seconds(2));
    //         cout<<"Task4 is done "<<endl;
    //     },
    //     { 3}
    //   }
    // };
   
    vector<Job> jobs = {
        {1, [](){ this_thread::sleep_for(1s); cout<<"Task1 done\n"; }, {}},
        {2, [](){ this_thread::sleep_for(1s); cout<<"Task2 done\n"; }, {}},
    
        {3, [](){ this_thread::sleep_for(1s); cout<<"Task3 done\n"; }, {1}},
        {4, [](){ this_thread::sleep_for(1s); cout<<"Task4 done\n"; }, {1}},
    
        {5, [](){ this_thread::sleep_for(1s); cout<<"Task5 done\n"; }, {2}},
        {6, [](){ this_thread::sleep_for(1s); cout<<"Task6 done\n"; }, {2}},
    
        {7, [](){ this_thread::sleep_for(1s); cout<<"Task7 done\n"; }, {3,4}},
        {8, [](){ this_thread::sleep_for(1s); cout<<"Task8 done\n"; }, {4,5}},
        {9, [](){ this_thread::sleep_for(1s); cout<<"Task9 done\n"; }, {6}},
    
        {10, [](){ this_thread::sleep_for(1s); cout<<"Task10 done\n"; }, {7}},
        {11, [](){ this_thread::sleep_for(1s); cout<<"Task11 done\n"; }, {8,9}},
    
        {12, [](){ this_thread::sleep_for(1s); cout<<"Task12 done\n"; }, {10,11}},
    };
    JobScheduler jobScheduler(jobs,2);
}
