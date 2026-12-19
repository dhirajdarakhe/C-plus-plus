
#include <iostream>
#include <new>
#include <utility>
#include <string>
// #include <bits/std++.h>

/*
int* p = static_cast<int*>(::operator new(sizeof(int)));

// Create int object inside allocated memory
new (p) int(10);

std::cout << *p;  // 10

// Destroy object
p->~int(); // Not valid for int; trivial destructor

// Release memory
::operator delete(p);





#include <iostream>
#include <string>
#include <new>

int main() {
    int n = 5;

    // 1. Allocate raw memory for 5 strings
    std::string* p = static_cast<std::string*>(
        ::operator new(n * sizeof(std::string))
    );

    // 2. Create 5 string objects using placement new
    for (int i = 0; i < n; i++) {
        new (p + i) std::string("Hello");
    }

    // 3. Print strings
    for (int i = 0; i < n; i++) {
        std::cout << p[i] << "\n";
    }

    // 4. Destroy all 5 string objects
    for (int i = 0; i < n; i++) {
        p[i].~basic_string();
    }

    // 5. Release raw memory
    ::operator delete(p);

    return 0;
}


*/
template <typename T>
class Vec
{
    T *data = nullptr;
    size_t sz = 0;
    size_t cap = 0;

    // Allocate raw memory (no objects created yet)
    T *allocate(size_t n)
    {
        return static_cast<T *>(::operator new(n * sizeof(T)));
    }

    // Increase capacity
    void grow(size_t newCap)
    {
        T *newData = allocate(newCap);
        size_t i = 0;

        try
        {
            // Move old elements into new memory
            for (; i < sz; i++)
            {
                new (newData + i)
                    T(std::move_if_noexcept(data[i]));
            }
        }
        catch (...)
        {
            // Destroy already-created elements
            while (i > 0)
            {
                newData[--i].~T();
            }

            ::operator delete(newData);
            throw;
        }

        // Destroy old elements
        for (size_t j = 0; j < sz; j++)
        {
            data[j].~T();
        }

        // Release old memory
        ::operator delete(data);

        data = newData;
        cap = newCap;
    }

public:
    Vec() = default;

    // Copy constructor
    Vec(const Vec &other)
    {
        if (other.sz > 0)
        {
            data = allocate(other.sz);
            cap = other.sz;

            try
            {
                for (; sz < other.sz; sz++)
                {
                    new (data + sz) T(other.data[sz]);
                }
            }
            catch (...)
            {
                clear();
                ::operator delete(data);
                throw;
            }
        }
    }

    // Move constructor // Rvalue Reference in C++.
    Vec(Vec &&other)
    {
        data = other.data;
        sz = other.sz;
        cap = other.cap;

        other.data = nullptr;
        other.sz = 0;
        other.cap = 0;
    }

    // Assignment using copy-and-swap
    Vec &operator=(Vec other)
    {
        std::swap(data, other.data);
        std::swap(sz, other.sz);
        std::swap(cap, other.cap);
        return *this;
    }

    // Destructor
    ~Vec()
    {
        clear();
        ::operator delete(data);
    }

    // Reserve memory
    void reserve(size_t n)
    {
        if (n > cap)
        {
            grow(n);
        }
    }

    // Insert element
    T &emplace_back(T f)
    {

        if (sz == cap)
        {

            // Double capacity
            grow(cap == 0 ? 1 : cap * 2);

            // Insert temporary into new memory
            new (data + sz) T(f);
        }
        else
        {
            new (data + sz) T(f);
        }

        return data[sz++];
    }

    void push_back(const T &value)
    {
        emplace_back(value);
    }

    void push_back(T &&value)
    {
        emplace_back(std::move(value));
    }

    // Remove last element
    void pop_back()
    {
        data[--sz].~T();
    }

    // Remove all elements
    void clear()
    {
        while (sz > 0)
        {
            pop_back();
        }
    }

    // Access elements
    T &operator[](size_t i)
    {
        return data[i];
    }

    size_t size() const
    {
        return sz;
    }

    size_t capacity() const
    {
        return cap;
    }

    T *begin()
    {
        return data;
    }

    T *end()
    {
        return data + sz;
    }
};

int main()
{
    Vec<std::string> v;

    v.push_back("Apple");
    v.push_back("Banana");
    v.push_back("Mango");
    v.push_back("Apple");
    v.push_back("Banana");
    v.push_back("Mango");
    v.push_back("Apple");
    v.push_back("Banana");
    v.push_back("Mango");

    std::cout << v[0] << "\n";
    std::cout << v[1] << "\n";
    std::cout << v[2] << "\n";

    std::cout << "Size: " << v.size() << "\n";
    std::cout << "Capacity: " << v.capacity() << "\n";

    return 0;
}
/*

I simplified a performance-critical decision system from a multi-step evaluation into a direct constant-time lookup,
so the platform could make decisions much faster during traffic-heavy live events.

Imagine a website or app deciding, in a split second, which advertisement to show a user. That decision happens while the page is loading, so it needs to be extremely fast.
Originally, the system had to go through 7 different checks every time it handled a request for certain live-event advertising deals.
A “live event” here could be something like a sports match, award show, election night, or product launch—moments when traffic spikes and advertisers care a lot about timing.
I redesigned that process so that instead of walking through 7 steps, the system could make the same decision in essentially one direct lookup.

The hot path is the most performance-sensitive part of the system—the code that runs for nearly every incoming request and has to finish very quickly.
If that path is slow, everything slows down:
pages load slower
ads may miss timing windows
servers need more compute
the system becomes harder to scale during traffic surges
So even a small optimization in the hot path can have a large real-world impact.



One of the projects I worked on was **SequencePlus**, a proposed sequential ad-serving platform inspired by continuous content feeds like Instagram Reels.
We designed it as part of an internal engineering hackathon.

The problem we wanted to solve was that traditional ad serving generally evaluates individual impressions independently.
As a result, users could receive repetitive advertisements or see campaign creatives in the wrong order.

Our idea was to maintain an advertising sequence for each user and campaign.

For example, an advertiser could configure three stages: **Awareness, Consideration and Conversion**, with separate creatives,
frequency caps and completion windows for each stage.
The system would determine which creative should be served next based on the user's previous interactions and campaign state.

From the backend perspective, we explored an architecture involving three main components: **Activate, AdServer and Aerospike**.

- **Activate** would handle campaign and deal configuration.
- **AdServer** would evaluate eligible deals and determine the next creative to serve.
- **Aerospike** would maintain user-level campaign state, such as the current stage, impression counts and timestamps.

The most challenging technical aspect we explored was **concurrency and state synchronization**.

Imagine two requests for the same user arriving at different AdServer instances simultaneously.
 Both requests could read the same previous campaign state and independently decide to serve the same creative. This could result in inconsistent sequence progression.

To address this problem, we proposed a **distributed locking mechanism** around the deal-clearing and state-transition operation.
The intention was to ensure that only one request could process a particular user-campaign combination at a time, preventing conflicting state updates.

The project involved thinking through several backend engineering challenges, including distributed state management, concurrency control,
frequency capping and maintaining consistent ad sequences.

**One important clarification is that SequencePlus remained at the design and proposal stage.** We developed the architecture and
explored the technical approach during the hackathon, but the project did not move into full implementation or production deployment.
  Further technical validation was needed before it could be taken forward.

Although it wasn't implemented, the project gave me valuable exposure to designing distributed backend systems and reasoning
about concurrency, consistency and state management.

If the interviewer asks...	Be clear about...
Did you implement it?	No, it remained a design proposal.
Did you use Aerospike?	It was part of the proposed architecture; don't claim a working integration.
Did you implement distributed locking?	No, you designed the proposed approach.
What was the main technical challenge?	Concurrent requests reading and updating the same user-campaign state.
What did you personally contribute?	Explain the specific architecture, problem analysis and design work you actually did.

One important suggestion: Avoid saying “we introduced distributed locking” or “this helped prevent conflicting state transitions.” Those statements sound like you implemented and tested the solution. Say “we proposed distributed locking to prevent conflicting state transitions.”

That distinction will help you handle follow-up questions confidently and honestly.

*/