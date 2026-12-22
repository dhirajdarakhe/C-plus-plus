// pool.cpp : fixed-size pool, intrusive free list
#include <cstddef>
#include <cstdint>
#include <cstdlib>
#include <cassert>
#include <iostream>
#include <new>
#include <bits/stdc++.h>

class Pool {
    // While a slot is FREE, its first bytes are reused as this "next" pointer.
    struct FreeNode { FreeNode* next; };

    void*        mem       = nullptr;   // one contiguous slab
    FreeNode*    freeHead  = nullptr;   // list threaded THROUGH the free slots
    std::size_t  slotSize  = 0;
    std::size_t  nslots    = 0;

    static constexpr std::size_t ALIGN = 16;

    static std::size_t alignUp(std::size_t n) {
        return (n + ALIGN - 1) & ~(ALIGN - 1);
    }

public:
    Pool(std::size_t objSize, std::size_t n) : nslots(n) {
        // slot must be able to hold a next pointer, and be 16B aligned
        slotSize = alignUp(objSize < sizeof(FreeNode) ? sizeof(FreeNode) : objSize);

        // std::aligned_alloc needs size to be a multiple of alignment (it is)
        mem = std::aligned_alloc(ALIGN, slotSize * n);
        if (!mem) throw std::bad_alloc();

        // build the free list in address order (loop backwards, push to front)
        for (std::size_t i = n; i-- > 0; ) {
            auto* slot = reinterpret_cast<FreeNode*>(
                static_cast<char*>(mem) + i * slotSize);
            slot->next = freeHead;
            freeHead = slot;
        }
    }

    ~Pool() { std::free(mem); }

    // the free list points into our own slab, so copying would break it
    Pool(const Pool&) = delete;
    Pool& operator=(const Pool&) = delete;

    void* allocate() {                          // O(1): pop the head
        FreeNode* s = freeHead;
        if (s) freeHead = s->next;
        return s;                               // nullptr when exhausted
    }

    void deallocate(void* p) {                  // O(1): push on the head
        if (!p) return;
        std::uintptr_t off = reinterpret_cast<std::uintptr_t>(p)
                           - reinterpret_cast<std::uintptr_t>(mem);
        assert(off < slotSize * nslots && off % slotSize == 0 && "foreign/misaligned ptr");

        auto* node = static_cast<FreeNode*>(p);
        node->next = freeHead;
        freeHead = node;
    }
};

int main() {
    Pool p(24, 4);

    void* a[4];
    for (int i = 0; i < 4; i++) {
        a[i] = p.allocate();
        assert(a[i]);
    }
    assert(p.allocate() == nullptr);            // exhausted

    p.deallocate(a[2]);
    assert(p.allocate() == a[2]);               // LIFO reuse, same slot

    std::cout << "pool OK\n";
}