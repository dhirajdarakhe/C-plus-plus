#include <iostream>
#include <string>
#include <queue>
#include <unordered_map>
#include <numeric> // For std::accumulate
#include <thread>  // For parallel runTask
using namespace std;

// cmd
// clang++ -std=c++14 -pthread two_queue_same_space.cpp -o a; ./a
// path
// cd /Users/dhirajdarakhe/CF-LC/Dhirax_thread_in_CPP/DONE/System\ Coding/
// -----------------------------------------------------------
struct cell{
    int data;
    int next;
    int start;
    int end;
}; 
const int MAX_SIZE = 100;

class TwoQueueSameSpace {
private:
    cell arr[MAX_SIZE];
    int q1_front = -1, q1_rear = -1;    
    int q2_front = -1, q2_rear = -1;
    int free_index = 0; // Points to the next free cell
    int free_cell = -1;
public:
    TwoQueueSameSpace() {
        for(int i = 0; i < MAX_SIZE; i++) {
            arr[i].data = 0; // 0 indicates free cell
            arr[i].next = -1;
        }
    };

    int freeSlot() {
        for(int i = free_index; i < MAX_SIZE; i++) {
            if(arr[i].data == 0) return i;
        }
        for(int i = 0; i < free_index; i++) {
            if(arr[i].data == 0) return i;
        }
        return -1; 
    }
    void insertQueue1(int value) {
        if(free_cell!= -1) free_index = freeSlot();
        else free_index = free_cell;
        if (free_index == -1) {
            std::cout << "Error: No space to insert in Queue 1\n";
            return;
        }
        cout << "free_index " << free_index << "\n";
        arr[free_index].data = value;
        arr[free_index].next = -1;
        if(free_cell == free_index) free_cell = -1;
        if (q1_rear == -1) {
            q1_front = free_index;
            q1_rear = free_index;
        } else {
            arr[q1_rear].next = free_index;
            q1_rear = free_index;
        }
        cout<<"q1_front " << q1_front << " q1_rear " << q1_rear <<  " " << arr[q1_rear].data << "\n";
        
    }
    
    void insertQueue2(int value) {

        if(free_cell!= -1) free_index = freeSlot();
        else free_index = free_cell;
        if (free_index == -1) {
            std::cout << "Error: No space to insert in Queue 2\n";
            return;
        }
        arr[free_index].data = value;
        arr[free_index].next = -1;
        if(free_cell == free_index) free_cell = -1;
        if (q2_rear == -1) {
            q2_front = free_index;
            q2_rear = free_index;
        } else {
            arr[q2_rear].next = free_index;
            q2_rear = free_index;
        }
        cout<<"q2_front " << q2_front << " q2_rear " << q2_rear <<  " " << arr[q2_rear].data << "\n";
    }

    void deleteQueue1() {
        if (q1_rear == -1) {
            std::cout << "Error: Queue 1 is empty\n";
            return;
        }
        int temp = q1_front;
        q1_front = arr[q1_front].next;
        arr[temp].data = 0; 
        arr[temp].next = -1; 
        free_cell = temp;
        if (q1_front == -1) {
            q1_rear = -1; 
        }
        // cout<<"After deletion q1_front " << q1_front << " q1_rear " << q1_rear << "\n";
        cout<<"After deletion arr[temp].data " << arr[temp].data << " arr[temp].next " << arr[temp].next << "\n";

    }
    void deleteQueue2() {
        if (q2_front == -1) {
            std::cout << "Error: Queue 2 is empty\n";
            return;
        }
        int temp = q2_front;
        q2_front = arr[q2_front].next;
        arr[temp].data = 0; 
        arr[temp].next = -1; 
        free_cell = temp;
        if (q2_front == -1) {
            q2_rear = -1; 
        }
        // cout<<"After deletion q2_front " << q2_front << " q2_rear " << q2_rear << "\n";
        cout<<"After deletion arr[temp].data " << arr[temp].data << " arr[temp].next " << arr[temp].next << "\n";
    }

};
// time complexity: O(n) for insert due to freeSlot search
// time complexity: O(1) for delete
// not ideal for time complexity but saves space by using single array
// add comments in code for explanation
int main(){
   
    TwoQueueSameSpace queues;
    queues.insertQueue1(10);
    queues.insertQueue1(20);
    queues.insertQueue2(30);
    queues.insertQueue2(40);
    queues.deleteQueue1();
    queues.deleteQueue2();

    return 0;

}