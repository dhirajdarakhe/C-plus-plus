// Problem Statement: Team-Based Playground Access Control
// A playground is shared by players from several teams. Each player runs as a separate thread. Design a thread-safe access manager that controls who can enter and leave.
// Rules
// One team at a time: players from different teams must never be inside together.
// Capacity: at most MAX_PLAYERS = 4 players can be inside at once.
// Waiting: a player who can't enter must block without busy-waiting.
// Fairness: waiting teams get the playground in the order they queued (FIFO).
// Large teams: a team with more than 4 players is split into groups of up to 4, and each group takes its own place in the queue.
// Joining: a player from the team currently inside may enter if there is a free spot.
// Handover: when the last player leaves, the playground becomes free and the next team in the queue takes it.
// Progress: there must be no deadlock, and every player must eventually get in.



#include <iostream>
#include <string>
#include <queue>
#include <mutex>
#include <condition_variable>
#include <thread>
#include <map>
#include <chrono>
using namespace std;

//  clang++ -std=c++17 -pthread 25_Tread_gateKepper.cpp -o a; ./a
const int MAX_PLAYERS = 4;

class PlaygroundAccessManager {

};

void player_thread(PlaygroundAccessManager& manager, const string& team_id, int player_num) {

    
}

int main() {
    srand(time(0));
    PlaygroundAccessManager manager;
    vector<thread> threads;

    cout << "--- Starting Simulation: Team A (12 players) attempts to enter first ---" << endl;
    for (int i = 1; i <= 12; ++i) {
        threads.emplace_back(player_thread, ref(manager), "Team_A", i);
        this_thread::sleep_for(chrono::milliseconds(10));
    }

    cout << "--- Team B (5 players) attempts to queue up ---" << endl;
    for (int i = 1; i <= 5; ++i) {
        threads.emplace_back(player_thread, ref(manager), "Team_B", i);
        this_thread::sleep_for(chrono::milliseconds(10)); 
    }

    cout << "--- Team C (5 players) attempts to queue up ---" << endl;
    for (int i = 1; i <= 5; ++i) {
        threads.emplace_back(player_thread, ref(manager), "Team_C", i);
        this_thread::sleep_for(chrono::milliseconds(10));
    }


    for (auto& t : threads) {
        if (t.joinable()) {
            t.join();
        }
    }

    cout << "\n--- SIMULATION COMPLETE ---" << endl;
    return 0;
}