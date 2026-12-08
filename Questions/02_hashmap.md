# C++ unordered_map — Internal Working & Interview Notes

**Interview Focus:** Arista Networks | C++ | Backend / Systems  
**Priority:** P0

---

# 1. What is unordered_map?

`unordered_map` stores data in key-value pairs.

```cpp
#include <iostream>
#include <unordered_map>
using namespace std;

int main() {
    unordered_map<string, int> mp;

    mp["apple"] = 10;
    mp["banana"] = 20;
    mp["orange"] = 30;

    cout << mp["apple"];  // 10
}
```

Internally, `unordered_map` uses a **Hash Table**.

Important characteristics:

- Stores key-value pairs.
- Keys must be unique.
- Does not maintain sorted order.
- Uses a hash function to locate elements.
- Average insertion, deletion and search complexity is O(1).

## map vs unordered_map

| Feature | map | unordered_map |
|---|---|---|
| Internal structure | Red-Black Tree (typically) | Hash Table |
| Ordering | Sorted keys | No sorted order |
| Search | O(log n) | Average O(1) |
| Insert | O(log n) | Average O(1) |
| Delete | O(log n) | Average O(1) |
| Worst-case search | O(log n) | O(n) |
| Duplicate keys | Not allowed | Not allowed |

---

# 2. Internal Working of unordered_map

Consider:

```cpp
unordered_map<string, int> mp;

mp["apple"] = 10;
mp["banana"] = 20;
mp["orange"] = 30;
```

How does it store these elements internally?

### Step 1: Hash Function

When we insert a key, the hash function generates a hash value.

```cpp
hash<string>{}("apple");
```

The hash function returns a `size_t` value.

For understanding, assume:

```text
hash("apple")  = 100
hash("banana") = 105
hash("orange") = 108
```

These are illustrative hash values, not actual guaranteed outputs.

### Step 2: Find Bucket Index

The hash value is mapped to a bucket.

Conceptually:

```cpp
bucket_index = hash_value % bucket_count;
```

Assume bucket_count = 8.

```text
apple  -> 100 % 8 = 4
banana -> 105 % 8 = 1
orange -> 108 % 8 = 4
```

Note: The modulo calculation is a simplified illustration. The C++ standard does not mandate this exact bucket-index calculation.

### Step 3: Store the Element

A simplified bucket representation:

```text
              HASH TABLE
                  |
          +----------------+
          | Bucket Array   |
          +----------------+
                  |
     +------------+------------+
     |            |            |
  Bucket 0     Bucket 1     Bucket 2
     |            |            |
    NULL       banana         NULL
                |
               20

  Bucket 3     Bucket 4     Bucket 5
     |            |            |
    NULL         apple         NULL
                  |
                 10
                  |
                orange
                  |
                 30

  Bucket 6     Bucket 7
     |            |
    NULL         NULL
```

**Remember the flow:**

```text
Key
 |
 v
Hash Function
 |
 v
Hash Value
 |
 v
Bucket Selection
 |
 v
Store Key-Value Pair
```

---

# 3. What is Collision?

Collision happens when two different keys map to the same bucket.

Example:

```text
hash("apple")  = 100
hash("orange") = 108

bucket_count = 8

100 % 8 = 4
108 % 8 = 4
```

Both keys map to bucket 4.

How does unordered_map handle this?

Common implementations use **Separate Chaining**.

Multiple elements are associated with the same bucket, commonly through linked nodes.

### Memory Diagram

```text
          BUCKET ARRAY

Bucket 0  -> NULL

Bucket 1  -> [banana, 20] -> NULL

Bucket 2  -> NULL

Bucket 3  -> NULL

Bucket 4  -> [apple, 10] -> [orange, 30] -> NULL

Bucket 5  -> NULL

Bucket 6  -> NULL

Bucket 7  -> NULL
```

### How does searching work?

Suppose:

```cpp
mp.find("orange");
```

Steps:

1. Calculate hash of "orange".
2. Find its bucket (Bucket 4).
3. Check the first key: "apple".
4. Compare using equality.
5. "apple" != "orange".
6. Move to the next element.
7. "orange" == "orange".
8. Return the iterator to that element.

**Important:**

Hash function finds the bucket.

Equality comparison finds the actual key.

Two different keys can have the same hash value. This is why we need equality comparison.

---

# 4. Hash Function and equal_to

Consider:

```cpp
unordered_map<string, int> mp;
```

There are two important operations internally:

### 1. Hash Function

```cpp
hash<string>{}("apple");
```

Converts the key into a hash value.

### 2. Equality Function

```cpp
equal_to<string>{}("apple", "apple");
```

Checks whether two keys are equal.

### Why do we need both?

Consider:

```text
hash("apple")  = 100
hash("orange") = 100
```

Both keys have the same hash value.

But:

```cpp
"apple" == "orange";  // false
```

Therefore:

- Hashing helps locate the bucket.
- Equality confirms the actual key.

### Important Rule

If two keys are equal, their hash values MUST be equal.

However, two different keys can have the same hash value.

---

# 5. What is Load Factor?

Load factor tells us how many elements are stored per bucket on average.

Formula:

```text
Load Factor = Number of Elements / Number of Buckets
```

Example:

```text
Number of elements = 8
Number of buckets  = 4

Load Factor = 8 / 4 = 2
```

C++:

```cpp
mp.load_factor();
```

### What is max_load_factor()?

It defines the maximum load factor threshold used by the container to determine when to rehash.

```cpp
mp.max_load_factor();
```

We can change it:

```cpp
mp.max_load_factor(0.7);
```

### Why is load factor important?

When load factor increases, collisions generally become more frequent.

More collisions can increase the time needed to search for an element.

---

# 6. What is Rehashing?

One of the MOST IMPORTANT interview questions.

Rehashing means creating a new bucket array and redistributing existing elements into the new buckets.

### Example

Before rehashing:

```text
Number of buckets = 4
Number of elements = 4

Load Factor = 4 / 4 = 1
```

Suppose max_load_factor = 1.

When another element is inserted, the load factor would exceed 1.

The container may rehash.

### Before Rehashing

```text
Bucket 0 -> Apple
Bucket 1 -> Banana
Bucket 2 -> Orange
Bucket 3 -> Mango
```

### After Rehashing (Illustrative)

```text
Bucket 0 -> Orange
Bucket 1 -> NULL
Bucket 2 -> Apple -> Mango
Bucket 3 -> NULL
Bucket 4 -> Banana
Bucket 5 -> NULL
Bucket 6 -> NULL
Bucket 7 -> NULL
```

### What happens internally?

1. A new bucket array is allocated.
2. Existing elements are redistributed.
3. Their new bucket locations are calculated.
4. The old bucket array is replaced.

### Why is rehashing expensive?

Because existing elements need to be redistributed.

- Average rehash complexity: O(n).
- Worst-case complexity: O(n²).

### How to avoid unnecessary rehashing?

Use `reserve()`.

```cpp
unordered_map<string, int> mp;

mp.reserve(1000);
```

This requests enough buckets to accommodate at least 1000 elements without exceeding the current maximum load factor.

### Difference between reserve() and rehash()

| Function | Meaning |
|---|---|
| reserve(n) | Prepares enough capacity for at least n elements |
| rehash(n) | Requests at least n buckets |

Remember:

```cpp
mp.reserve(1000);
mp.rehash(1000);
```

These two calls are NOT equivalent.

---

# 7. What happens when we use mp[key]?

Consider:

```cpp
unordered_map<string, int> mp;

mp["apple"] = 10;
```

What does operator[] do?

1. Searches for the key.
2. If key exists, returns a reference to its value.
3. If key does not exist, inserts a new element.
4. The value is value-initialized.
5. Returns a reference to the new value.

Example:

```cpp
cout << mp["banana"];
```

Output:

```text
0
```

Why?

Because banana does not exist.

`operator[]` inserts it with an integer value initialized to zero.

### Important Interview Trap

If you only want to check whether a key exists, avoid operator[].

Use:

```cpp
auto it = mp.find("banana");

if (it != mp.end()) {
    cout << it->second;
}
```

Or:

```cpp
mp.at("banana");
```

`at()` does not insert a missing key. It throws `std::out_of_range`.

---

# 8. find(), count(), contains(), at()

| Function | Purpose |
|---|---|
| find(key) | Returns iterator if found, otherwise end() |
| count(key) | Returns 1 if found, otherwise 0 |
| contains(key) | Returns true or false (C++20) |
| at(key) | Returns reference to value; throws if missing |
| operator[] | Returns value reference; inserts if missing |

Example:

```cpp
auto it = mp.find("apple");

if (it != mp.end()) {
    cout << it->second;
}
```

---

# 9. Iterator and Reference Invalidation During Rehash

Very important for C++ interviews.

When rehashing happens:

| Object | What happens? |
|---|---|
| Iterators | Invalidated |
| References to elements | Remain valid |
| Pointers to elements | Remain valid |
| Bucket positions | May change |

### Example

```cpp
unordered_map<int, string> mp;

mp[1] = "Hello";

auto it = mp.find(1);

string& ref = it->second;

// Rehash
mp.rehash(100);

// Reference remains valid
cout << ref;

// DO NOT USE old iterator it
```

Why?

Rehashing invalidates iterators because the bucket structure changes.

But pointers and references to elements remain valid because the elements themselves are not invalidated by rehashing.

---

# 10. Two Different Types of Collisions

### Case 1: Same Hash Value

```text
hash("apple")  = 100
hash("orange") = 100
```

Both keys produce the same hash value.

### Case 2: Different Hash Values, Same Bucket

```text
hash("apple")  = 100
hash("orange") = 108

bucket_count = 8

100 % 8 = 4
108 % 8 = 4
```

Different hash values, but same bucket.

Both situations cause bucket collisions.

The equality function distinguishes the actual keys.

---

# 11. Custom Hash Function

Suppose we have:

```cpp
struct Point {
    int x;
    int y;
};
```

We want to use Point as a key in unordered_map.

C++ does not provide a default std::hash implementation for our custom Point type.

We need to define our own hash function and equality operation.

### Complete Example

```cpp
#include <iostream>
#include <unordered_map>
using namespace std;

struct Point {
    int x;
    int y;

    bool operator==(const Point& other) const {
        return x == other.x && y == other.y;
    }
};

struct PointHash {
    size_t operator()(const Point& p) const {
        size_t h1 = hash<int>{}(p.x);
        size_t h2 = hash<int>{}(p.y);

        return h1 ^ (h2 << 1);
    }
};

int main() {
    unordered_map<Point, int, PointHash> mp;

    mp[{10, 20}] = 100;
    mp[{30, 40}] = 200;

    cout << mp[{10, 20}];

    return 0;
}
```

Output:

```text
100
```

### Understand this declaration

```cpp
unordered_map<Point, int, PointHash> mp;
```

Template structure:

```cpp
unordered_map<Key, Value, Hash, KeyEqual>
```

Here:

- Point = Key type.
- int = Value type.
- PointHash = Custom hash function.
- KeyEqual = Equality function (defaults to std::equal_to<Point>).

We provided operator==, which the default equality function uses.

### Important Rule

If two keys are equal, their hash values MUST be equal.

The reverse is not necessary.

---

# 12. Time Complexity

| Operation | Average | Worst Case |
|---|---:|---:|
| Insert | O(1) | O(n) |
| Search | O(1) | O(n) |
| Delete | O(1) | O(n) |
| Rehash | O(n) average | O(n²) |

### Why is worst-case O(n)?

If many keys collide and end up in the same bucket, searching may require checking many elements.

Example:

```text
Bucket 0 -> NULL

Bucket 1 -> Apple -> Banana -> Orange -> Mango -> Grapes

Bucket 2 -> NULL
```

Searching for Grapes may require checking all five elements.

Therefore, worst-case lookup is O(n).

---

# 13. Important Arista Interview Questions

## P0 — Must Prepare

1. Explain the internal working of unordered_map.
2. What is a hash table?
3. What is a collision? How is it handled?
4. What happens if two different keys have the same hash?
5. What is load factor?
6. What is max_load_factor?
7. What is rehashing? Why is it expensive?
8. Difference between reserve() and rehash()?
9. Why is unordered_map O(1) on average but O(n) in the worst case?
10. What happens when you access a missing key using operator[]?
11. Difference between find(), at() and operator[]?
12. What happens to iterators and references after rehashing?
13. How do you use a custom class as a key?
14. Why must equal keys have equal hash values?

## P1 — Additional Questions

15. Difference between map and unordered_map?
16. Can unordered_map contain duplicate keys?
17. What does bucket_count() return?
18. What does max_load_factor() control?
19. Is unordered_map thread-safe?
20. How can hash collisions affect performance?
21. What makes a good hash function?
22. What is heterogeneous lookup?

---

# 14. Quick Revision — Memorize Before Interview

```text
1. unordered_map internally uses a hash table.

2. Hash function converts a key into a hash value.

3. Hash value helps identify the bucket.

4. Multiple keys can map to the same bucket.
   This is called collision.

5. Equality comparison identifies the actual key.

6. Load Factor = Elements / Buckets.

7. Rehashing redistributes elements into a new
   bucket array.

8. reserve(n) prepares capacity for n elements.

9. rehash(n) requests at least n buckets.

10. Rehash invalidates iterators but does not
    invalidate pointers or references to elements.

11. operator[] inserts a missing key.

12. Average complexity = O(1).

13. Worst-case complexity = O(n).

14. Equal keys MUST have equal hash values.
```

---

# 15. Whiteboard Practice — What You Must Be Able to Draw

Before the interview, practise drawing these four diagrams without looking at notes:

**1. Internal Hash Table**

```text
Key -> Hash Function -> Hash Value -> Bucket
```

**2. Collision Handling**

```text
Bucket 2 -> [Apple, 10] -> [Orange, 30] -> NULL
```

**3. Rehashing**

```text
OLD BUCKET ARRAY          NEW BUCKET ARRAY
----------------          ----------------
Bucket 0 -> Apple         Bucket 0 -> Orange
Bucket 1 -> Banana        Bucket 1 -> NULL
Bucket 2 -> Orange        Bucket 2 -> Apple
Bucket 3 -> Mango         Bucket 3 -> Banana
                          Bucket 4 -> Mango
```

**4. Custom Hash**

```text
Point{x, y}
    |
    v
Custom Hash Function
    |
    v
Hash Value
    |
    v
Bucket
    |
    v
Equality Comparison
```

---

# Final Interview Strategy

For Arista, prioritize:

1. Internal working of hash table.
2. Collision handling and separate chaining.
3. Load factor and rehashing.
4. reserve() vs rehash().
5. Iterator invalidation.
6. Custom hash function and equality.
7. Average vs worst-case complexity.

**Practical exercise:** Implement a basic hash table from scratch using an array of buckets and linked lists. Support insert(), find(), and erase().

This will make the internal working much easier to explain during a whiteboard interview.