// The Traffic Light Problem (4-way intersection)
// Problem statement
// An intersection has four approaches: North, East, South, West. A single traffic light controller gives the green light to one direction at a time, rotating in order (N → E → S → W → N).
// Rules:
// One direction at a time: only cars from the direction that currently has the green light may cross. All other directions wait.
// Each car is a thread. Cars arrive at random times from random directions.
// A controller thread changes the light every fixed interval (3 seconds here), cycling through directions.
// Fairness (FCFS): within one direction, cars cross in the order they arrived.
// Thread-safe, no deadlock, no car crossing on red.


#include <iostream>
#include <thread>
#include <exception>
#include <mutex>
#include <shared_mutex>
#include <string>
#include <map>
#include <queue>
// #include <enum>





enum Direction { NORTH = 0, EAST = 1, SOUTH = 2, WEST = 3 };
// cmd 
// clang++ -std=c++17 -pthread 20_Traffic_problem.cpp -o a; ./a
const char* dir_str[] = {"NORTH", "EAST", "SOUTH", "WEST"};
const int green_duration_ms = 3000; // 3 seconds green light per direction

// ---------------------- Shared Data ----------------------
Direction current_green = EAST; // initial green light
std::mutex traffic_mtx;         // for current_green variable
std::condition_variable cv;     // to notify cars when green light changes

int cars_crossing = 0;          // number of cars currently crossing

// int waiting_cars[4] = {0, 0, 0, 0};
std::queue<int> waiting_cars[4]; // queues to hold waiting car IDs for each direction


// ---------------------- Traffic Light Controller ----------------------`

void  TrafficLightController(){
    while(true){
        std::this_thread::sleep_for(std::chrono::milliseconds(green_duration_ms));
        std::unique_lock<std::mutex> lock(traffic_mtx);
        current_green = static_cast<Direction>( (current_green+1) %4);
        std::cout << "Traffic Light changed to " << dir_str[current_green] << std::endl;
        cv.notify_all(); // Notify all waiting cars
    }
}

// Implemented FCFS alogorithm for cars waiting in each direction

// ---------------------- Car Thread Function ----------------------


void car_coming_from_direction(int id, Direction dir) {
    std::unique_lock<std::mutex> lock(traffic_mtx);

    waiting_cars[dir].push(id);
    cv.wait(lock, [&]{ return current_green == dir && waiting_cars[dir].front() == id; });

    waiting_cars[dir].pop();
    std::cout << "[" << dir_str[dir] << "] Car " << id << " is crossing.\n";
    lock.unlock();
    cv.notify_one();

    std::this_thread::sleep_for(std::chrono::milliseconds(100));

    lock.lock();
    std::cout << "[" << dir_str[dir] << "] Car " << id << " has crossed.\n";
    std::this_thread::sleep_for(std::chrono::milliseconds(3));
    cv.notify_all();
    
}


void  car(Direction dir, int id){
   
    if(dir == SOUTH) car_coming_from_direction(id, SOUTH);
    else if(dir == NORTH) car_coming_from_direction(id, NORTH);
    else if(dir == EAST) car_coming_from_direction(id, EAST);
    else if(dir == WEST) car_coming_from_direction(id, WEST);
}

int main() {
  
    std::thread traffic_light_thread(TrafficLightController);

    std::vector<std::thread> car_threads;
    int car_id = 0;

    // Simulate cars arriving at random intervals
    for(int i=0; i<2000; i++){
        Direction dir = static_cast<Direction>(rand() % 4);
        car_threads.emplace_back(car, dir, car_id++);
        std::this_thread::sleep_for(std::chrono::milliseconds(300));
    }

    for(auto& t : car_threads){
        if(t.joinable())
            t.join();
    }

    // Note: In a real application, you would have a way to gracefully stop the traffic light thread.
    // For this demo, we will detach it and let the program end.
    traffic_light_thread.detach();

    return 0;
}