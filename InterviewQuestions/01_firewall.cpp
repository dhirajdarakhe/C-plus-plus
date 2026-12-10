#include <bits/stdc++.h>
using namespace std;

struct Node {
    Node* child[2] = {nullptr, nullptr};
    Node* dst = nullptr;     // root of the destination trie, used when a source prefix ends here
    bool ruleEnds = false;   // used inside the destination trie
};

class Firewall {
    Node* root = new Node();

    static uint32_t toInt(const string& ip) {
        unsigned a, b, c, d;
        sscanf(ip.c_str(), "%u.%u.%u.%u", &a, &b, &c, &d);
        return (a << 24) | (b << 16) | (c << 8) | d;
    }

    static Node* insertPrefix(Node* start, uint32_t ip, int len) {
        Node* cur = start;
        for (int i = 31; i > 31 - len; i--) {
            int bit = (ip >> i) & 1;
            if (!cur->child[bit]) cur->child[bit] = new Node();
            cur = cur->child[bit];
        }
        return cur;   // node where the prefix ends
    }

    static bool matchDst(Node* dstRoot, uint32_t ip) {
        Node* cur = dstRoot;
        if (cur->ruleEnds) return true;           // rule with /0
        for (int i = 31; i >= 0 && cur; i--) {
            cur = cur->child[(ip >> i) & 1];
            if (cur && cur->ruleEnds) return true;
        }
        return false;
    }

public:
    // add rule: src/srcLen -> dst/dstLen is allowed
    void addRule(const string& src, int srcLen, const string& dst, int dstLen) {
        Node* s = insertPrefix(root, toInt(src), srcLen);
        if (!s->dst) s->dst = new Node();
        Node* d = insertPrefix(s->dst, toInt(dst), dstLen);
        d->ruleEnds = true;
    }

    bool isAllowed(const string& src, const string& dst) {
        uint32_t s = toInt(src), d = toInt(dst);
        Node* cur = root;
        if (cur->dst && matchDst(cur->dst, d)) return true;   // source /0 rule
        for (int i = 31; i >= 0 && cur; i--) {
            cur = cur->child[(s >> i) & 1];
            if (cur && cur->dst && matchDst(cur->dst, d)) return true;
        }
        return false;   // default deny
    }
};

int main() {
    Firewall fw;
    fw.addRule("10.0.0.0", 8, "192.168.1.0", 24);
    fw.addRule("172.16.0.0", 12, "8.8.8.0", 24);

    cout << fw.isAllowed("10.5.6.7", "192.168.1.50") << "\n";   // 1 (allowed)
    cout << fw.isAllowed("10.5.6.7", "8.8.8.8") << "\n";        // 0 (blocked)
    cout << fw.isAllowed("172.16.2.2", "8.8.8.8") << "\n";      // 1 (allowed)
}

/*

---

## Problem statement in easy words

You are building a **firewall**. It has a list of **rules**, and each rule says:

> "Traffic coming **from** this range of IPs, going **to** this range of IPs, is **allowed** (or blocked)."

For example:
- Rule 1: from `10.0.0.0/8` to `192.168.1.0/24` → **allow**
- Rule 2: from `172.16.0.0/12` to `8.8.8.0/24` → **allow**

You need to write a function:

```cpp
bool isAllowed(string srcIP, string dstIP);
```

It tells whether a request from `srcIP` to `dstIP` should pass or be blocked. A request that matches no rule is blocked (the usual default).

The challenge is to make the check **fast**, because a real firewall checks millions of packets.

---

## Expected steps to reach the answer

### Step 1: Ask clarifying questions
Interviewers like this. Ask:
- Are ranges in CIDR form (`10.0.0.0/8`) or as start-end?
- IPv4 only, or IPv6 too?
- Do we have only allow rules, or both allow and deny?
- If two rules match, which one wins?
- Many rule updates, or mostly lookups?

### Step 2: Start with the brute force
Keep a list of rules and loop through all of them for each request.
- Time: O(number of rules) per request.
- Simple but slow for many rules.

### Step 3: Try the hashmap and explain why it fails
Store every allowed IP in a hashmap.
- A range like `10.0.0.0/8` has about **16 million IPs**, and a `/0` range has about 4 billion.
- Storing each one costs huge **space**, and inserting a rule costs huge **time**.
- A hashmap also can't answer "does this IP fall in some range?" without listing every IP.

### Step 4: Spot the pattern
A CIDR range is just a **prefix of bits**. `10.0.0.0/8` means "the first 8 bits are `00001010`". Checking whether an IP is in a range means checking whether the range's prefix matches the IP's first bits, which is a **prefix-matching problem**, so a **Trie** is the natural fit.

### Step 5: Build a Trie for one IP
- Each node has 2 children (bit 0 and bit 1).
- A rule of length `/n` inserts only the first `n` bits.
- The node where the prefix ends is marked as "a rule ends here".

### Step 6: Handle source and destination together
- Two separate tries don't work. Source matching rule 1 and destination matching rule 2 would wrongly pass, because **the pair must belong to the same rule**.
- Fix: use **one trie**. After the source prefix ends, that node points to a **second-level trie for destination prefixes**.
- The rule is then tied to one source and one destination together.

### Step 7: Write the code

```cpp
#include <bits/stdc++.h>
using namespace std;

struct Node {
    Node* child[2] = {nullptr, nullptr};
    Node* dst = nullptr;     // root of the destination trie, used when a source prefix ends here
    bool ruleEnds = false;   // used inside the destination trie
};

class Firewall {
    Node* root = new Node();

    static uint32_t toInt(const string& ip) {
        unsigned a, b, c, d;
        sscanf(ip.c_str(), "%u.%u.%u.%u", &a, &b, &c, &d);
        return (a << 24) | (b << 16) | (c << 8) | d;
    }

    static Node* insertPrefix(Node* start, uint32_t ip, int len) {
        Node* cur = start;
        for (int i = 31; i > 31 - len; i--) {
            int bit = (ip >> i) & 1;
            if (!cur->child[bit]) cur->child[bit] = new Node();
            cur = cur->child[bit];
        }
        return cur;   // node where the prefix ends
    }

    static bool matchDst(Node* dstRoot, uint32_t ip) {
        Node* cur = dstRoot;
        if (cur->ruleEnds) return true;           // rule with /0
        for (int i = 31; i >= 0 && cur; i--) {
            cur = cur->child[(ip >> i) & 1];
            if (cur && cur->ruleEnds) return true;
        }
        return false;
    }

public:
    // add rule: src/srcLen -> dst/dstLen is allowed
    void addRule(const string& src, int srcLen, const string& dst, int dstLen) {
        Node* s = insertPrefix(root, toInt(src), srcLen);
        if (!s->dst) s->dst = new Node();
        Node* d = insertPrefix(s->dst, toInt(dst), dstLen);
        d->ruleEnds = true;
    }

    bool isAllowed(const string& src, const string& dst) {
        uint32_t s = toInt(src), d = toInt(dst);
        Node* cur = root;
        if (cur->dst && matchDst(cur->dst, d)) return true;   // source /0 rule
        for (int i = 31; i >= 0 && cur; i--) {
            cur = cur->child[(s >> i) & 1];
            if (cur && cur->dst && matchDst(cur->dst, d)) return true;
        }
        return false;   // default deny
    }
};

int main() {
    Firewall fw;
    fw.addRule("10.0.0.0", 8, "192.168.1.0", 24);
    fw.addRule("172.16.0.0", 12, "8.8.8.0", 24);

    cout << fw.isAllowed("10.5.6.7", "192.168.1.50") << "\n";   // 1 (allowed)
    cout << fw.isAllowed("10.5.6.7", "8.8.8.8") << "\n";        // 0 (blocked)
    cout << fw.isAllowed("172.16.2.2", "8.8.8.8") << "\n";      // 1 (allowed)
}
```

### Step 8: Demonstrate with examples
Run 3 or 4 cases like the ones in `main`:
- A request that matches a rule (allowed).
- A request where the source matches but the destination doesn't (blocked). This shows why source and destination must be in the same structure.
- A request that matches nothing (blocked).
- An edge case like a `/0` rule (matches everything) or `/32` (a single IP).

### Step 9: Say the complexity
- **Insert:** O(32 + 32) = O(1) per rule.
- **Lookup:** at most 32 source steps, and at each step up to 32 destination steps, so O(32 × 32), which is constant, **independent of the number of rules**.
- **Space:** proportional to the total prefix bits stored, which is far less than the hashmap.

---

## One-line summary to say in the interview

> "I first thought of a hashmap, but ranges contain millions of IPs, so it is too costly. Since a CIDR range is a bit prefix, I used a Trie. I keep source and destination in one trie by linking each source-prefix end to a destination trie, so the pair is matched together. Lookup takes constant time, independent of the number of rules."

Send the next question when you're ready. Since it's nearly midnight, try to get some sleep too. Good luck!
*/