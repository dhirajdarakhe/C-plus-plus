#include <iostream>
#include <thread>
#include <mutex>
#include <condition_variable>
#include <vector>
#include <set>
#include <chrono>
#include <queue>

std::mutex mtx;
std::condition_variable cv;

int taxi_count = 0;
std::set<int> current_groups;
const int MAX_CAPACITY = 4;
bool taxi_available = true;  // true => taxi ready for passengers

// Rule: Group 1 rides alone; Groups 2 & 3 can share
bool group_compatible(const std::set<int>& cur, int new_group) {
    if (cur.empty()) return true;
    for (int g : cur)
        if ((g == 1 && new_group != 1) || (g != 1 && new_group == 1))
            return false;
    return true;
}

std::queue<std::pair<int, int>> passenger_queue;
void passenger(int id, int group) {
    std::unique_lock<std::mutex> lock(mtx);
    passenger_queue.push({id, group});

    // Wait until taxi is available, not full, and group-compatible
    cv.wait(lock, [&] {
        return taxi_available && taxi_count < MAX_CAPACITY
               && group_compatible(current_groups, group) && !passenger_queue.empty() && passenger_queue.front().first == id;
    });

    taxi_count++;
    current_groups.insert(group);
    std::cout << "Passenger " << id << " (Group " << group << ") entered. Count = " << taxi_count << "\n";

    passenger_queue.pop();

    // If taxi full → leave
    if (taxi_count == MAX_CAPACITY ||
        (taxi_count > 0 && passenger_queue.empty()) ||
        (taxi_count > 0 && !passenger_queue.empty() && !group_compatible(current_groups, passenger_queue.front().second))) {

        taxi_available = false; // taxi now busy
        std::cout << "Taxi full! Leaving with groups: ";
        for (auto g : current_groups) std::cout << g << " ";
        std::cout << "\n";

        lock.unlock();
        std::this_thread::sleep_for(std::chrono::seconds(2));  // simulate ride
        lock.lock();

        taxi_count = 0;
        current_groups.clear();
        taxi_available = true; // taxi ready again
        std::cout << "Taxi returned and is ready.\n";
    } 
    cv.notify_all(); // wake up other waiting passengers
}


int main() {
    std::vector<std::thread> threads;
    std::vector<int> groups = {1, 2, 2, 2, 3, 2, 2, 3, 1,1,1,1,1, 2, 3, 2};

    for (int i = 0; i < groups.size(); ++i) {
        threads.emplace_back(passenger, i + 1, groups[i]);
        std::this_thread::sleep_for(std::chrono::milliseconds(200));
    }

    for (auto &t : threads) t.join();

    std::this_thread::sleep_for(std::chrono::seconds(3));
    std::cout << "Simulation complete.\n";
    return 0;
}