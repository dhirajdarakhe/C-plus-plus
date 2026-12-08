#include <iostream>
#include <string>
#include <map>
#include <unordered_map>
#include <chrono>
#include <vector>
#include <stdexcept>
#include <algorithm>
#include <utility> // For std::pair and std::make_pair
#include <thread>  // For sleep_for
#include <string>
using namespace std;

// --- Type Definitions ---
using EventID = int;
using LogID = int;
using Timestamp = long long;

struct LogEntry {
    LogID log_id; // Still needed for the delete function input
    std::string content;
};

// **CORRECTED STRUCTURE:** Composite Key <Timestamp, LogID> for uniqueness and ordering.
using CompositeKey = string;
using logId = string;
using CompositValue = string;

// The top-level data structure mapping EventID to its ordered log map
std::unordered_map<EventID,  map<CompositeKey, CompositValue>> event_map;

// Simple global counter for unique Log IDs
LogID global_log_counter = 1;

Timestamp get_current_timestamp() {
    // Returns current time in milliseconds
    return std::chrono::duration_cast<std::chrono::milliseconds>(
        std::chrono::system_clock::now().time_since_epoch()
    ).count();
}

// --- Core Functions ---

/**
 * @brief Adds a log entry using the Composite Key <Timestamp, LogID>.
 * * Complexity: O(log n).
 */
string to_string1(long long x) {
    return std::to_string(x);
}
CompositeKey add_log(EventID event_id, const std::string content) {
    // 1. Get unique ID and Timestamp
    LogID current_log_id = global_log_counter++;
    int ts = get_current_timestamp();

    // 2. Create the Log Entry
    CompositValue value = content;
    
    // 3. Create the Composite Key
    CompositeKey key = to_string1(ts) + '_' + to_string1(current_log_id);

    // 4. Insert into the event's sorted map (O(log n))
    event_map[event_id][key] = value;

    std::cout << "[ADD] Event " << event_id << ": Log " << current_log_id 
              << " added with Key <" << ts << ", " << current_log_id << ">" << std::endl;
              
    return key;
}

/**
 * @brief Deletes a specific log entry by its unique Log ID.
 * * Complexity: O(n) because we must search the map values to find the LogID.
 */
void delete_log(EventID event_id, logId log_id) {
    auto event_it = event_map.find(event_id);
    if (event_it == event_map.end()) {
        std::cout << "[DELETE] Error: Event " << event_id << " not found." << std::endl;
        return;
    }

    auto& logs = event_it->second;

    // Search the map for the log_id in the value (O(n) linear scan)
    for (auto it = logs.begin(); it != logs.end(); ++it) {
        if (it->first == log_id) {
            // Once found, deletion using the iterator is O(1) + rebalancing O(log n)
            logs.erase(it); 
            std::cout << "[DELETE] Event " << event_id << ": Log " << log_id << " successfully deleted." << std::endl;
            return;
        }
    }

    std::cout << "[DELETE] Error: Log " << log_id << " not found in Event " << event_id << "." << std::endl;
}

/**
 * @brief Prints k logs according to the timestamp (optimized feature).
 * * Complexity: O(log n + k).
 */

int getTime(const CompositeKey& key) {
    size_t pos = key.find('_');
    if (pos == string::npos) throw std::invalid_argument("Invalid CompositeKey format");
    return std::stoll(key.substr(0, pos));
}
void print_k_logs(EventID event_id, int k, bool newest_first = true) {
    auto event_it = event_map.find(event_id);
    if (event_it == event_map.end()) {
        std::cout << "\n[PRINT] Error: Event " << event_id << " not found." << std::endl;
        return;
    }

    const auto& logs = event_it->second;
    int count = 0;

    std::cout << "\n--- Printing " << k << " " << (newest_first ? "NEWEST" : "OLDEST") 
              << " Logs for Event " << event_id << " ---" << std::endl;

    if (logs.empty()) {
        std::cout << "  (No logs available)" << std::endl;
        return;
    }

    if (newest_first) {
        // Iterate BACKWARDS from the end (newest) (O(log n) to find the end, O(k) to iterate)
        for (auto it = logs.rbegin(); it != logs.rend() && count < k; ++it, ++count) {
            std::cout << "  [" << count + 1 << "] Log ID " << it->first
                      << " | Timestamp: " << getTime(it->first)
                      << " | Content: \"" << it->second << "\"" << std::endl;
        }
    } else {
        // Iterate FORWARDS from the beginning (oldest) (O(1) to find begin, O(k) to iterate)
        for (auto it = logs.begin(); it != logs.end() && count < k; ++it, ++count) {
            std::cout << "  [" << count + 1 << "] Log ID " << it->first
            << " | Timestamp: " << getTime(it->first)
            << " | Content: \"" << it->second << "\"" << std::endl;
        }
    }
}

// --- Driver Code ---
int main() {
    std::cout << "--- Event Log Manager Implementation (Composite Key) ---" << std::endl;
    
    // Add logs to Event 1
    logId log_a1 = add_log(101, "User joined event.");
    // Small pause to ensure unique timestamps for this demo, though the composite key handles collisions.
    std::this_thread::sleep_for(std::chrono::milliseconds(1)); 
    logId log_a2 = add_log(101, "Posted a comment.");
    std::this_thread::sleep_for(std::chrono::milliseconds(1));
    logId log_a3 = add_log(101, "Shared the event.");
    std::this_thread::sleep_for(std::chrono::milliseconds(1));
    logId log_a4 = add_log(101, "Final response update."); 

    // --- Optimization Feature Check ---
    
    // Print 2 newest logs for Event 1 (O(log n + k))
    print_k_logs(101, 2, true); 
    
    // Print 3 oldest logs for Event 1 (O(k))
    print_k_logs(101, 3, false); 

    // --- Delete Feature Check ---
    
    // Delete the second oldest log (Log A2)
    delete_log(101, log_a2);
    
    // Check the remaining logs (Should see A1, A3, A4)
    print_k_logs(101, 4, false); 

    return 0;
}