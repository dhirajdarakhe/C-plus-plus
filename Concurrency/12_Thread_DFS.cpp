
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
