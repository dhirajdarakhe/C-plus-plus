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
