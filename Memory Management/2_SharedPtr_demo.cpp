// SharedPtr_demo.cpp
// clang++ -std=c++17 2_SharedPtr_demo.cpp -o a; ./a
// @author : Dhiraj
// @brief  Demonstrating creation and usage of std::shared_ptr
// References:
// https://en.cppreference.com/w/cpp/memory/shared_ptr
// https://en.cppreference.com/w/cpp/memory/make_shared

#include <iostream>
#include <memory>
#include <string>

// A simple class to demonstrate shared ownership
class FileDownloader {
public:
    FileDownloader(const std::string& filename) : m_filename(filename) {
        std::cout << "[FileDownloader] Opening file: " << m_filename << std::endl;
    }
    
    void UpdateFile(const std::string& newFilename) {
        m_filename = newFilename;
        std::cout << "[FileDownloader] Updated file to: " << m_filename << std::endl;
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
    std::cout << "[main] Demonstrating std::shared_ptr" << std::endl;

    // Case 1: Creating shared_ptr using make_shared (preferred)
    auto p1 = std::make_shared<FileDownloader>("data.txt");
    p1->download();
    std::cout << "[main] p1.use_count() = " << p1.use_count() << std::endl;

    // Case 2: Copying shared_ptr (reference count increases)
    std::shared_ptr<FileDownloader> p2 = p1;
    std::cout << "[main] After copy, p1.use_count() = " << p1.use_count()
              << ", p2.use_count() = " << p2.use_count() << std::endl;
    p2->download();

    // case 2.1: Updating through one shared_ptr reflects in others
    p2->UpdateFile("new_data.txt");
    p1->download(); // Should reflect updated filename
    p2->download();

    // Case 3: Resetting one shared_ptr (does not delete until last owner gone)
    p1.reset();
    std::cout << "[main] After reset p1, p1.use_count() = "
              << (p1 ? std::to_string(p1.use_count()) : "nullptr")
              << ", p2.use_count() = " << p2.use_count() << std::endl;

    // Case 4: Passing shared_ptr to function
    auto printDownloader = [](std::shared_ptr<FileDownloader> ptr) {
        std::cout << "[Lambda] use_count inside function = " << ptr.use_count() << std::endl;
        ptr->download();
    };
    printDownloader(p2);
    std::cout << "[main] After function, p2.use_count() = " << p2.use_count() << std::endl;

    // Case 5: Custom deleter with shared_ptr
    auto customDeleter = [](FileDownloader* f) {
        std::cout << "[CustomDeleter] Cleaning up resource" << std::endl;
        delete f;
    };
    std::shared_ptr<FileDownloader> p3(new FileDownloader("video.mp4"), customDeleter);
    p3->download();

    std::cout << "[main] Exiting program" << std::endl;
    return 0;
}

/*
-----------------------------------------
THEORY: Using std::shared_ptr
-----------------------------------------

1. Creation:
   auto p = std::make_shared<T>(args...);
   - Preferred (exception safe, single allocation for object + control block)

2. Shared ownership:
   - Multiple shared_ptr can point to the same resource
   - Internally uses reference counting

3. Reference count:
   - p.use_count() gives number of owners
   - Resource is deleted only when last shared_ptr is destroyed/reset

4. Reset:
   - p.reset(); reduces count
   - If count == 0 → deletes resource

5. Copying:
   - Increases reference count

6. Passing to functions:
   - Passing by value increases count
   - Pass by const ref if no ownership transfer needed

7. Custom deleter:
   - Allows custom cleanup logic

-----------------------------------------
EXAMPLES:

Case 1: Basic creation
auto p = std::make_shared<int>(42);

Case 2: Copying
std::shared_ptr<int> p2 = p; // both point to same int

Case 3: Resetting
p.reset(); // count goes down, resource deleted if last

Case 4: Custom deleter
auto del = [](FILE* f){ if(f) fclose(f); };
std::shared_ptr<FILE> file(fopen("a.txt","r"), del);

-----------------------------------------
Key points:
- Use make_shared() instead of new
- Multiple shared_ptr can own a resource
- Uses reference counting
- Be careful of cyclic references (use weak_ptr to break cycles)



Cyclic References Problem
If A holds a shared_ptr<B> and B holds a shared_ptr<A>, they form a cycle → reference count never goes to zero → memory leak.
Fix: use std::weak_ptr for one of them to break the cycle



*/

