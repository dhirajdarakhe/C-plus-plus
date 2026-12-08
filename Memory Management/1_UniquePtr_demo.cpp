// UniquePtr_demo.cpp
// clang++ -std=c++17 1_UniquePtr_demo.cpp -o a; ./a
// @author :  Dhiraj
// @brief  Demonstrating creation and usage of std::unique_ptr
// References:
// https://en.cppreference.com/w/cpp/memory/unique_ptr
// https://en.cppreference.com/w/cpp/memory/make_unique

#include <iostream>
#include <memory>
#include <string>

// A simple class to demonstrate ownership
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
    std::cout << "[main] Demonstrating std::unique_ptr" << std::endl;

    // Case 1: Creating unique_ptr using make_unique (preferred)
    auto p1 = std::make_unique<FileDownloader>("data.txt");
    p1->download();

    // Case 2: Transferring ownership (move)
    std::unique_ptr<FileDownloader> p2 = std::move(p1);
    if (!p1) {
        std::cout << "[main] p1 is now nullptr after move" << std::endl;
    }
    p2->download();

    // Case 3: Resetting pointer (old resource deleted, new one assigned)
    p2.reset(new FileDownloader("log.txt"));
    p2->download();

    // Case 4: Releasing ownership (manual control)
    FileDownloader* rawPtr = p2.release();
    std::cout << "[main] Ownership released. Must delete manually!" << std::endl;
    delete rawPtr;

    // Case 5: unique_ptr with custom deleter
    auto customDeleter = [](FileDownloader* f) {
        std::cout << "[CustomDeleter] Cleaning up resource" << std::endl;
        delete f;
    };
    std::unique_ptr<FileDownloader, decltype(customDeleter)>
        p3(new FileDownloader("video.mp4"), customDeleter);
    p3->download();

    std::cout << "[main] Exiting program" << std::endl;
    return 0;
}

/*
-----------------------------------------
THEORY: Using std::unique_ptr
-----------------------------------------

1. Creation:
   auto p = std::make_unique<T>(args...);
   - Preferred over raw new
   - Exception safe

2. Exclusive ownership:
   - Cannot copy
   - Only move allowed (std::move)

3. Reset:
   - p.reset(newObj); // deletes old, takes new ownership
   - p.reset();       // deletes old, becomes nullptr

4. Release:
   - raw = p.release(); // p becomes nullptr, user must delete raw manually

5. Custom deleter:
   - Allows custom cleanup logic for special resources (e.g., fclose for FILE*)

6. Destruction:
   - Automatically calls delete on owned object when going out of scope
   - Prevents memory leaks

-----------------------------------------
EXAMPLES:

Case 1: Basic creation
auto p = std::make_unique<int>(42);

Case 2: Ownership transfer
std::unique_ptr<int> p2 = std::move(p);

Case 3: Resetting
p2.reset(new int(100));

Case 4: Releasing
int* raw = p2.release();
delete raw;

Case 5: Custom deleter
auto del = [](FILE* f){ if(f) fclose(f); };
std::unique_ptr<FILE, decltype(del)> file(fopen("a.txt","r"), del);

-----------------------------------------
Key points:
- Use make_unique() instead of new
- Only one unique_ptr can own a resource
- Always move, never copy
- Safer and faster than shared_ptr if no shared ownership needed



A std::unique_ptr is like the sole owner of a house key.
Only one person (unique_ptr) can hold the key at a time.
If you give the key to someone else (using std::move), you no longer have it — your copy becomes empty (nullptr).
Because only one person ever has the key, there’s no confusion about who should lock the door (delete the object) when leaving.
So: At any point, only one unique_ptr owns the resource → meaning only one pointer is responsible for deleting the object.


*/