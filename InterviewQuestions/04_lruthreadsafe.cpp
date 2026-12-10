// lru.cpp : thread-safe LRU cache, O(1) get/put, hash map + sentinel doubly linked list
#include <unordered_map>
#include <mutex>
#include <optional>
#include <thread>
#include <vector>
#include <cstdio>
#include <cassert>

template <class K, class V>
class LRUCache {
    struct Node { K key; V val; Node *prev, *next; };
public:
    explicit LRUCache(std::size_t cap) : cap_(cap) {
        head_.next = &tail_; tail_.prev = &head_;           // sentinels: no null checks anywhere
        head_.prev = nullptr; tail_.next = nullptr;
    }
    ~LRUCache() { for (Node* n = head_.next; n != &tail_; ) { Node* nx = n->next; delete n; n = nx; } }
    LRUCache(const LRUCache&) = delete;
    LRUCache& operator=(const LRUCache&) = delete;

    std::optional<V> get(const K& k) {
        std::lock_guard<std::mutex> lk(m_);                 // get MUTATES recency -> needs the exclusive lock
        auto it = map_.find(k);
        if (it == map_.end()) return std::nullopt;
        move_to_front(it->second);
        return it->second->val;
    }

    void put(const K& k, V v) {
        std::lock_guard<std::mutex> lk(m_);
        auto it = map_.find(k);
        if (it != map_.end()) { it->second->val = std::move(v); move_to_front(it->second); return; }
        if (map_.size() == cap_) {                          // evict the least recently used (just before tail)
            Node* lru = tail_.prev;
            unlink(lru);
            map_.erase(lru->key);
            delete lru;
        }
        Node* n = new Node{k, std::move(v), nullptr, nullptr};
        push_front(n);
        map_[k] = n;
    }

    std::size_t size() { std::lock_guard<std::mutex> lk(m_); return map_.size(); }

private:
    void unlink(Node* n)     { n->prev->next = n->next; n->next->prev = n->prev; }
    void push_front(Node* n) { n->next = head_.next; n->prev = &head_; head_.next->prev = n; head_.next = n; }
    void move_to_front(Node* n) { unlink(n); push_front(n); }

    std::size_t cap_;
    Node head_{}, tail_{};
    std::unordered_map<K, Node*> map_;
    std::mutex m_;
};

int main() {
    LRUCache<int, int> c(2);
    c.put(1, 1); c.put(2, 2);
    assert(c.get(1) == 1);                                  // 1 becomes most recent
    c.put(3, 3);                                            // evicts 2
    assert(!c.get(2).has_value());
    assert(c.get(3) == 3 && c.get(1) == 1);
    c.put(1, 10);                                           // update keeps size
    assert(c.get(1) == 10 && c.size() == 2);

    LRUCache<int, int> big(100);                            // concurrency smoke test
    std::vector<std::thread> ts;
    for (int t = 0; t < 4; ++t)
        ts.emplace_back([&big, t] { for (int i = 0; i < 20000; ++i) { big.put((i * 7 + t) % 250, i); big.get(i % 250); } });
    for (auto& th : ts) th.join();
    assert(big.size() == 100);
    puts("LRU OK");
    return 0;
}