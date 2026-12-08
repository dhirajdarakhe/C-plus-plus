// WeakPtr_demo.cpp
// clang++ -std=c++17 3_WeakPtr_demo.cpp -o a; ./a
// @author : Dhiraj
// @brief  Demonstrating creation and usage of std::weak_ptr
// References:
// https://en.cppreference.com/w/cpp/memory/weak_ptr

#include <iostream>
#include <memory>
#include <string>

// A simple class to demonstrate weak_ptr usage
class FileDownloader {
public:
    FileDownloader(const std::string& filename) : m_filename(filename) {
        std::cout << "[FileDownloader] Opening file: " << m_filename << std::endl;
    }
    ~FileDownloader() {
        std::cout << "[FileDownloader] Closing file: " << m_filename << std::endl;
    }
    void download() {
        std::cout << "[FileDownloader] Downloading " << m_filename << std::endl;
    }
private:
    std::string m_filename;
};

int main() {
    std::cout << "[main] Demonstrating std::weak_ptr" << std::endl;

    // Case 1: Create shared_ptr (owner)
    std::shared_ptr<FileDownloader> sp = std::make_shared<FileDownloader>("data.txt");
    sp->download();
    std::cout << "[main] sp.use_count() = " << sp.use_count() << std::endl;

    // Case 2: Create weak_ptr from shared_ptr (non-owner)
    std::weak_ptr<FileDownloader> wp = sp;
    std::cout << "[main] After weak_ptr creation: sp.use_count() = " << sp.use_count() << std::endl;

    // Case 3: Locking weak_ptr to use resource
    if (auto locked = wp.lock()) {
        std::cout << "[main] wp.lock() succeeded, use_count = " << locked.use_count() << std::endl;
        locked->download();
    }

    // Case 4: Reset shared_ptr, weak_ptr becomes expired
    sp.reset();
    std::cout << "[main] After sp.reset(), wp.expired() = " << std::boolalpha << wp.expired() << std::endl;

    // Case 5: Locking expired weak_ptr
    if (auto locked = wp.lock()) {
        locked->download();
    } else {
        std::cout << "[main] wp.lock() failed, object already destroyed" << std::endl;
    }

    std::cout << "[main] Exiting program" << std::endl;
    return 0;
}

/*
-----------------------------------------
THEORY: Using std::weak_ptr
-----------------------------------------

1. Purpose:
   - A weak_ptr is a "non-owning" smart pointer.
   - It observes a shared_ptr but does not affect reference count.
   - Used to break cyclic references (shared_ptr loops).

2. Creation:
   - Created from a shared_ptr.
   - Example: std::weak_ptr<T> wp = sp;

3. Expiration:
   - wp.expired() returns true if resource is gone.
   - wp.lock() tries to create a shared_ptr from weak_ptr.
     -> Returns empty shared_ptr if resource destroyed.

4. Use case:
   - Avoiding memory leaks in cyclic references.
   - Example: two objects referencing each other.

5. Example cycle fix:
   struct Node {
       std::shared_ptr<Node> next;
       std::weak_ptr<Node>   prev; // weak_ptr breaks cycle
   };

-----------------------------------------
EXAMPLES:

Case 1: Basic creation
auto sp = std::make_shared<int>(42);
std::weak_ptr<int> wp = sp;

Case 2: Locking
if (auto p = wp.lock()) {
    // safe access
}

Case 3: Expired
sp.reset();
if (wp.expired()) {  object gone }

-----------------------------------------
Key points:
- weak_ptr does not keep resource alive
- Must use lock() before accessing
- Helps solve cyclic reference problem with shared_ptr



🏠 House Analogy
shared_ptr = You have the keys to a house.
As long as at least one person has a key, the house stays open.
When the last person gives back the key → the house is destroyed.
weak_ptr = You don’t have the keys, but you have the address written on paper.
You can check: “Is the house still standing?” (expired()).
If it’s still there, you can go get a real key (lock()) and enter.
But just having the address does not keep the house alive.
*/

