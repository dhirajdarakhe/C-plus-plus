#include <iostream>
#include <mutex>
using namespace std;

class Singleton {
private:
    static Singleton* instance;
    static mutex mtx;

    // Private constructor
    Singleton() {
        cout << "Singleton object created" << endl;
    }

public:
    // Delete copy constructor and assignment operator
    Singleton(const Singleton&) = delete;
    Singleton& operator=(const Singleton&) = delete;

    // Static method to get single instance
    static Singleton* getInstance() {
        if (instance != nullptr) return instance;   // Double-checked locking is used in singleton to reduce locking overhead.
        lock_guard<mutex> lock(mtx);

        if (instance == nullptr) {
            instance = new Singleton();
        }
        return instance;
    }

    void showMessage() {
        cout << "Hello from Singleton class" << endl;
    }
};

// Initialize static members
Singleton* Singleton::instance = nullptr;
mutex Singleton::mtx;

int main() {
    Singleton* s1 = Singleton::getInstance();
    s1->showMessage();

    Singleton* s2 = Singleton::getInstance();
    s2->showMessage();

    if (s1 == s2) {
        cout << "Both pointers point to the same instance" << endl;
    } else {
        cout << "Different instances created" << endl;
    }

    return 0;
}