// The Print Queue problem (Printers and Employees)
// Problem statement
// Several employees submit print jobs, and a small number of printers print them. The rules:
// Jobs are SMALL (about 1 second to print) or LARGE (about 4 seconds).
// There are 2 printers (threads) and 5 employees (threads), each submitting 4 jobs.
// Priority: small jobs go before large jobs.
// Thread-safe, no busy-waiting, and every job must eventually be printed.

#include <iostream>
#include <thread>
#include <mutex>
#include <condition_variable>
#include <queue>
#include <vector>
#include <chrono>
#include <cstdlib>
#include <ctime>

enum JobType { SMALL, LARGE };

struct PrintJob {
    int id;
    JobType type;
};

// ----------------------- Shared Resources -----------------------
std::mutex queue_mutex;
std::condition_variable cv;

std::queue<PrintJob> small_jobs;
std::queue<PrintJob> large_jobs;

const int NUM_PRINTERS = 2;

// ----------------------- Utility -----------------------
void print_job(int printer_id, PrintJob job) {
    std::cout << "[Printer " << printer_id << "] Printing job " << job.id 
              << " (" << (job.type == SMALL ? "SMALL" : "LARGE") << ")\n";

    // simulate printing time
    if (job.type == SMALL) std::this_thread::sleep_for(std::chrono::seconds(1));
    else std::this_thread::sleep_for(std::chrono::seconds(4));

    std::cout << "[Printer " << printer_id << "] Finished job " << job.id << "\n";
}

// ----------------------- Printer Thread -----------------------
void printer_thread(int printer_id) {
    while (true) {
        PrintJob job;

        std::unique_lock<std::mutex> lock(queue_mutex);
        cv.wait(lock, [] { return !small_jobs.empty() || !large_jobs.empty(); });

        // Priority: process small jobs first
        if (!small_jobs.empty()) {
            job = small_jobs.front();
            small_jobs.pop();
            print_job(printer_id, job);
        } else if (!large_jobs.empty()) {
            job = large_jobs.front();
            large_jobs.pop();
            print_job(printer_id, job);
        } 
    }
}

// ----------------------- Employee Thread -----------------------
void employee_thread(int emp_id, int num_jobs) {
    for (int i = 0; i < num_jobs; i++) {
        JobType type = (std::rand() % 2 == 0) ? SMALL : LARGE;
        PrintJob job = {emp_id * 100 + i, type};

        {
            std::lock_guard<std::mutex> lock(queue_mutex);
            if (type == SMALL) small_jobs.push(job);
            else large_jobs.push(job);

            std::cout << "[Employee " << emp_id << "] Submitted job " << job.id
                      << " (" << (type == SMALL ? "SMALL" : "LARGE") << ")\n";
        }
        cv.notify_one();

        // simulate time between submissions
        std::this_thread::sleep_for(std::chrono::milliseconds(200));
    }
}

// ----------------------- Main -----------------------
int main() {
    std::srand(std::time(nullptr)); // seed for rand()

    const int NUM_EMPLOYEES = 5;
    const int JOBS_PER_EMPLOYEE = 4;

    // Start printer threads
    std::vector<std::thread> printers;
    for (int i = 0; i < NUM_PRINTERS; i++)
        printers.emplace_back(printer_thread, i + 1);

    // Start employee threads
    std::vector<std::thread> employees;
    for (int i = 1; i <= NUM_EMPLOYEES; i++)
        employees.emplace_back(employee_thread, i, JOBS_PER_EMPLOYEE);

    // Join employee threads
    for (auto &t : employees) t.join();

    // Notify printers in case jobs finished
    cv.notify_all();

    // Detach printer threads
    for (auto &t : printers) t.detach();


    std::this_thread::sleep_for(std::chrono::seconds(1));

    std::cout << "\nAll print jobs finished.\n";
    return 0;
}
