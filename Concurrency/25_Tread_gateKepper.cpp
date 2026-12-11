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
private:
    mutex mtx;
    condition_variable cv;

    string current_team_id;
    int current_player_count;
    
    queue<string> waiting_teams_queue;
    map<string, int> is_team_in_queue;

    bool is_team_next(const string& team_id) const {
        if (waiting_teams_queue.empty()) {
            return false;
        }
        return waiting_teams_queue.front() == team_id;
    }

public:
    PlaygroundAccessManager() : current_player_count(0) {}
    void Player_Enter(const string& team_id) {
            
        unique_lock<mutex> lock(mtx);
        cout << "[" << team_id << "] Player arrived. Current State: Team=" << current_team_id 
             << ", Count=" << current_player_count << endl;

        
            if (is_team_in_queue[team_id] % MAX_PLAYERS == 0) {
                cout <<" is_team_in_queue " <<is_team_in_queue[team_id] << " " << MAX_PLAYERS << endl;
                waiting_teams_queue.push(team_id);
                cout << "  [" << team_id << "] Team joined the waiting queue." << endl;
            }

        is_team_in_queue[team_id]++;
        cout <<" is_team_in_queue " <<is_team_in_queue[team_id] << " " << MAX_PLAYERS << endl;
        cv.wait(lock, [&]() {
            if (current_team_id == team_id && current_player_count < MAX_PLAYERS) {
                return true;
            }
            if (current_team_id.empty() && is_team_next(team_id)) {
                return true;
            }
            return false;
        });

       

        if (current_team_id.empty()) {
         
            current_team_id = team_id;
            
           
            waiting_teams_queue.pop();

            current_player_count = 1;
            cout << "  -> [" << team_id << "] *** CLAIMED PLAYGROUND ***. Count=1" << endl;
        } 
        
        else if (current_team_id == team_id && current_player_count < MAX_PLAYERS) {
            current_player_count++;
            cout << "  -> [" << team_id << "] Player admitted. New Count=" << current_player_count << endl;
        } 
        
        else {
            cout << "  -> [" << team_id << "] ERROR: Admission failed after waking up." << endl;
        }
    }

    void Player_Exit(const string& team_id) {
        unique_lock<mutex> lock(mtx);
        
        if (current_team_id != team_id) {
            cout << "  [" << team_id << "] ERROR: Player tried to exit when a different team was inside." << endl;
            return;
        }

        current_player_count--;
        is_team_in_queue[team_id]--;
        cout << "  [" << team_id << "] Player exited. New Count=" << current_player_count << endl;

        if (current_player_count == 0) {
            cout << "  [" << team_id << "] *** TEAM CLEARED PLAYGROUND ***." << endl;
            current_team_id.clear();
            
            cv.notify_all(); 
        }
    }
};

void player_thread(PlaygroundAccessManager& manager, const string& team_id, int player_num) {
    string player_name = team_id + "-" + to_string(player_num);
    
    manager.Player_Enter(team_id);
    this_thread::sleep_for(chrono::milliseconds(200 + (rand() % 100)));
    manager.Player_Exit(team_id);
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