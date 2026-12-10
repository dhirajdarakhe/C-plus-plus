#include <iostream>
#include <thread>
#include <mutex>
#include <condition_variable>
#include <vector>
#include <chrono>
#include <queue>

const int BOAT_CAPACITY = 3;


std::condition_variable cv;
enum Type { NONE, PIRATE, NINJA };
Type boat_turn = NONE;

// The River Crossing problem (Pirates and Ninjas)
// Problem statement
// Pirates and Ninjas want to cross a river on a boat. The rules:
// The boat holds exactly 3 people (BOAT_CAPACITY).
// Never mix the two groups. A boat carries only Pirates or only Ninjas.
// The boat leaves when it is full, or when no one else of the same group can join (the queue is empty or the next person is from the other group).
// People board in arrival order (FIFO), so nobody starves.
// Each person is a thread. The solution must be thread-safe, with no deadlock and no one left behind.


std::mutex queue_mx;
std::queue<std::pair<int, Type>> waiting_queue; // 0: Pirates, 1: Ninjas
int p = 0;
int n = 0;
int onboard = 0;
// Barrier-style boarding function
void board_boat(Type type, int id) {
    
    std::unique_lock<std::mutex> lock(queue_mx);
    waiting_queue.push({id, type});
    std::cout << (type == PIRATE ? "[Pirates] " : "[Ninjas] ") << "Boat came  \n";
    // Wait until it is your type's turn and boat has space
    cv.wait(lock, [&] { return (boat_turn == NONE || boat_turn == type) && onboard < BOAT_CAPACITY 
        && waiting_queue.front().first == id; });
    std::cout << (type == PIRATE ? "[Pirates] " : "[Ninjas] ") << "Boarding Boat: ID " << id << "\n";

    onboard++;
    boat_turn = type;
    waiting_queue.pop();
    
    lock.unlock();
    cv.notify_all();
    std::this_thread::sleep_for(std::chrono::seconds(10));
    lock.lock();

    // Last thread triggers crossing 
    // /Users/dhirajdarakhe/CF-LC/Dhirax_thread_in_CPP/DONE/21_River_Crossing.cpp
    // cd /Users/dhirajdarakhe/CF-LC/Dhirax_thread_in_CPP/DONE/
    // clang++ -std=c++14 -pthread 21_River_Crossing.cpp -o a; ./a
    if (onboard == BOAT_CAPACITY || (onboard > 0 && waiting_queue.empty()) || (onboard > 0 && waiting_queue.front().second != type)) {
        
        std::cout << "onboard == BOAT_CAPACITY" << (onboard == BOAT_CAPACITY) << "\n";
        std::cout << "(onboard > 0 && waiting_queue.empty())" << (onboard > 0 && waiting_queue.empty()) << "\n";
        std::cout << "(onboard > 0 && waiting_queue.front().second != type  )" << (onboard > 0 && waiting_queue.front().second != type) << "\n";
        
        std::cout << (type == PIRATE ? "[Pirates] " : "[Ninjas] ") 
            << "Boat is crossing with " << onboard << " people\n";
            if(type == PIRATE) p += onboard;
            else n += onboard;
        onboard = 0;
        boat_turn = NONE;
        std::this_thread::sleep_for(std::chrono::milliseconds(100));
    } 
    cv.notify_all();
}

void pirate(int id) { board_boat(PIRATE, id); }
void ninja(int id) { board_boat(NINJA, id); }

int main() {
    const int TOTAL_PIRATES = 6;
    const int TOTAL_NINJAS = 5;

    std::vector<std::thread> threads;

    for (int i = 1; i <= 10; i++) {
        threads.emplace_back(pirate, i);
        threads.emplace_back(ninja, i+100);
    }

    for (auto &t : threads) t.join();

    std::cout << "All trips completed!\n";
    std::cout << "Total Pirates crossed: " << p << "\n";
    std::cout << "Total Ninjas crossed: " << n << "\n";
    std::cout << "Total people crossed: " << (p + n) << "\n";
    return 0;
}
