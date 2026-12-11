// The Elevator problem (Up/Down passengers)
// Problem statement
// An elevator carries at most 4 people. Passengers want to go UP or DOWN, and each is a thread. The rules:
// Capacity: at most 4 inside at once.
// Same direction only: the elevator never carries UP and DOWN passengers together. If it is moving UP, only UP passengers may board.
// Direction change: the direction can switch only when the elevator is empty.
// No starvation: a steady stream of UP passengers must not block DOWN passengers forever.
// Thread-safe, with no deadlock.

#include <iostream>
#include <thread>
#include <mutex>
#include <condition_variable>
#include <vector>
#include <chrono>
#include <random>


enum Direction { NONE, UP, DOWN };

std::mutex mx;
std::condition_variable cv;

Direction current_direction = NONE;
int inside_count = 0;
int waiting_up = 0;
int waiting_down = 0;
const int MAX_CAPACITY = 4;

// Utility function for random sleep
void random_sleep(int min_ms = 200, int max_ms = 500) {
    static std::mt19937 rng(std::random_device{}());
    std::uniform_int_distribution<int> dist(min_ms, max_ms);
    std::this_thread::sleep_for(std::chrono::milliseconds(dist(rng)));
}

void ElevatorPassenger(Direction dir, int id) {
    std::unique_lock<std::mutex> lock(mx);

    if (dir == UP) waiting_up++;
    else waiting_down++;

    // Wait until elevator goes in your direction and has space
    cv.wait(lock, [&]{
        if (dir == UP)
            return (current_direction == NONE || current_direction == UP) && (inside_count < MAX_CAPACITY);
        else
            return (current_direction == NONE || current_direction == DOWN) && (inside_count < MAX_CAPACITY);
    });

    // Enter elevator
    inside_count++;
    if (dir == UP) waiting_up--; else waiting_down--;
    current_direction = dir;
    std::cout << (dir == UP ? "Up" : "Down") << " passenger " << id << " entered elevator. Inside: " << inside_count << "\n";

    lock.unlock();

    // Simulate riding the elevator
    random_sleep(300, 600);

    lock.lock();
    inside_count--;
    std::cout << (dir == UP ? "Up" : "Down") << " passenger " << id << " exited elevator. Inside: " << inside_count << "\n";

    // If elevator is empty, switch direction if needed
    if (inside_count == 0) {
        if (dir == UP && waiting_down > 0) current_direction = DOWN;
        else if (dir == DOWN && waiting_up > 0) current_direction = UP;
        else if (waiting_up > 0) current_direction = UP;
        else if (waiting_down > 0) current_direction = DOWN;
        else current_direction = NONE;
    }

    lock.unlock();
    cv.notify_all();
}

int main() {
    const int total_passengers = 12;
    std::vector<std::thread> threads;

    // Randomly assign passengers to go UP or DOWN
    for (int i = 0; i < total_passengers; i++) {
        Direction dir = (i % 2 == 0) ? UP : DOWN;
        threads.emplace_back(ElevatorPassenger, dir, i+1);
        random_sleep(50, 150); // stagger arrivals slightly
    }

    for (auto& t : threads) t.join();

    std::cout << "\nAll passengers have ridden the elevator.\n";
    return 0;
}
