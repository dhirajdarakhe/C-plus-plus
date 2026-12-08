#include <bits/stdc++.h>
using namespace std;

class IdAllocator {
    struct Node { unsigned id; Node* next; };
    Node* head = nullptr;          // freed IDs (reused first)
    unsigned nextNew = 0;          // never-used IDs start here
    unsigned maxId;                // total capacity
    vector<bool> used;             // 1 bit per ID, to catch invalid/double free

public:
    explicit IdAllocator(unsigned maxId) : maxId(maxId), used(maxId, false) {}

    IdAllocator(const IdAllocator&) = delete;
    IdAllocator& operator=(const IdAllocator&) = delete;

    ~IdAllocator() {
        while (head) { Node* t = head; head = head->next; delete t; }
    }

    // returns -1 if router is full
    long long assign() {
        unsigned id;
        if (head) {                              // reuse a freed ID
            Node* n = head;
            head = head->next;
            id = n->id;
            delete n;
        } else if (nextNew < maxId) {            // give a brand new ID
            id = nextNew++;
        } else {
            return -1;                           // full
        }
        used[id] = true;
        return id;
    }

    // returns false if the ID is invalid or already free
    bool freeId(unsigned id) {
        if (id >= maxId || !used[id]) return false;
        used[id] = false;
        head = new Node{id, head};
        return true;
    }
};

int main() {
    IdAllocator r(3);
    cout << r.assign() << "\n";    // 0
    cout << r.assign() << "\n";    // 1
    cout << r.assign() << "\n";    // 2
    cout << r.assign() << "\n";    // -1 (full)

    cout << r.freeId(1) << "\n";   // 1 (success)
    cout << r.freeId(1) << "\n";   // 0 (double free rejected)
    cout << r.freeId(99) << "\n";  // 0 (invalid ID rejected)

    cout << r.assign() << "\n";    // 1 (reused)
}