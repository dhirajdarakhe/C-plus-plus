#include <chrono>
#include <functional>
#include <mutex>
#include <string>
#include <unordered_map>
#include <vector>
using namespace std;
// using Clock = chrono::steady_clock;

// Token bucket for ONE key (e.g. userId or userId:campaignId)
struct Bucket {
    double tokens;
    chrono::steady_clock::time_point last;
};

class RateLimiter {
    struct Shard {
        mutex mu;
        unordered_map<string, Bucket> map;
    };
    vector<Shard> shards_;
    double ratePerSec_;   // refill speed
    double capacity_;     // max burst

    Shard& shardFor(const string& key) {
        return shards_[hash<string>{}(key) % shards_.size()];
    }
public:
    RateLimiter(double ratePerSec, double capacity, size_t numShards = 64)
        : shards_(numShards), ratePerSec_(ratePerSec), capacity_(capacity) {}

    // true = allowed, false = rejected
    bool allow(const string& key) {
        Shard& sh = shardFor(key);
        auto now = chrono::steady_clock::now();
        lock_guard<mutex> lock(sh.mu);          // only this shard is locked

        auto it = sh.map.find(key);
        if (it == sh.map.end())                 // new key starts with a full bucket
            it = sh.map.emplace(key, Bucket{capacity_, now}).first;

        Bucket& b = it->second;
        // double secs = chrono::duration<double>(now - b.last).count();
        double secs = chrono::duration<double>(now - b.last).count();
        b.tokens = min(capacity_, b.tokens + secs * ratePerSec_);  // lazy refill
        b.last = now;

        if (b.tokens >= 1.0) { b.tokens -= 1.0; return true; }
        return false;
    }
};