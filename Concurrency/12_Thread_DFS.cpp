
// clang++ -std=c++17 -pthread 12_Thread_DFS.cpp -o a; ./a

#include <iostream>
#include <vector>
#include <string>
#include <unordered_map>
#include <thread>
#include <mutex>

// Dummy HtmlParser interface (simulate behavior)
class HtmlParser {
public:
    std::vector<std::string> getUrls(const std::string& url) {
        // For demo: hardcoded URLs (in real scenario this fetches from HTML)
        if (url == "root.com") return {"a.com", "b.com", "c.com"};
        if (url == "a.com")   return {"a1.com", "a2.com"};
        if (url == "b.com")   return {"b1.com"};
        return {};
    }
};

class MultiThreadedWebCrawler {
    std::unordered_map<std::string, int> vis; // visited map
    std::mutex mtx;

public:
    void executeDFS(std::string url, HtmlParser* htmlParser) {
        std::unique_lock<std::mutex> lock(mtx);

        // Skip if already visited
        if (vis.count(url)) {
            return;
        }

        vis[url] = 1;
        std::cout << "Visiting: " << url << std::endl;

        lock.unlock(); // release lock before crawling children

        // Spawn threads for each child
        std::vector<std::thread> threads;
        for (auto& node : htmlParser->getUrls(url)) {
            threads.emplace_back(&MultiThreadedWebCrawler::executeDFS, this, node, htmlParser);
        }

        // Join all child threads
        for (auto& t : threads) {
            t.join();
        }
    }
};

int main() {
    HtmlParser parser;
    MultiThreadedWebCrawler crawler;

    crawler.executeDFS("root.com", &parser);

    return 0;
}


/*

# std::thread with a member function: notes

## The code

```cpp
std::vector<std::thread> threads;
for (auto& node : htmlParser->getUrls(url)) {
    threads.emplace_back(&MultiThreadedWebCrawler::executeDFS, this, node, htmlParser);
}
```

## Rule

`std::thread(callable, arg1, arg2, ...)`: the first argument is the function, and everything after it is passed to that function.

## Why 4 arguments

| # | Argument | Role |
|---|---|---|
| 1 | `&MultiThreadedWebCrawler::executeDFS` | Which function to run (member function pointer) |
| 2 | `this` | Which object to run it on |
| 3 | `node` | 1st real parameter of `executeDFS` |
| 4 | `htmlParser` | 2nd real parameter of `executeDFS` |

The function has 2 real parameters. The extra one is `this`, so the call takes 4 arguments.

## Do we pass a pointer to the function?

It depends on the kind of function.
Free (non-member) functions: no & needed. The function name already converts to a pointer automatically, so these are identical:
cpp
std::thread t1(myFunc, 5);
std::thread t2(&myFunc, 5);   // same thing

Member functions: yes, you must use & with the class name. There is no automatic conversion for member functions, so you have to write the pointer explicitly:
cpp
std::thread t(&MultiThreadedWebCrawler::executeDFS, this, node, htmlParser);



## Why `this`

Because a member function can't run by itself: it needs an object to work on. `this` is that object.

## What a member function secretly takes

When you write a member function:

```cpp
class MultiThreadedWebCrawler {
    void executeDFS(std::string url, HtmlParser htmlParser);
};
```

the compiler actually treats it like this:

```cpp
void executeDFS(MultiThreadedWebCrawler* this, std::string url, HtmlParser htmlParser);
```

There is a **hidden first parameter**, `this`, pointing to the object. That's how the function knows which object's data (members like `visited`, `mutex`, `hostname`) to use.

## Normal call vs thread call

A normal call supplies `this` for you:

```cpp
crawler.executeDFS(node, htmlParser);   // compiler passes &crawler automatically
```

`std::thread` doesn't see that syntax. You give it a list of pieces, so you must supply the hidden parameter yourself:

```cpp
std::thread t(&MultiThreadedWebCrawler::executeDFS, this, node, htmlParser);
//            ^ which function                      ^ which object   ^ real arguments
```

## What `this` means here

You are inside a member function of `MultiThreadedWebCrawler`, so `this` is a pointer to the **current crawler object**. Passing it says: "run `executeDFS` on this same crawler."

That matters because all threads then share the same object, so they share the same `visited` set and the same mutex. That is exactly what you want for a multithreaded crawler.

## If you passed a different object

```cpp
MultiThreadedWebCrawler other;
std::thread t(&MultiThreadedWebCrawler::executeDFS, &other, node, htmlParser);
```

The thread would use `other`'s data instead. Without any object, the code won't compile, because the thread has nothing to call the function on.

## One line to remember

`this` is the object the member function runs on; `std::thread` can't add it for you, so you pass it explicitly right after the function pointer.

*/