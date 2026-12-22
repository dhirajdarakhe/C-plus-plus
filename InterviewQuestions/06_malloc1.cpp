
#include <cstddef>
#include <cstdint>
#include <cstring>
#include <cassert>
#include <iostream>

class Allocator {
    static constexpr std::size_t ARENA_SIZE = 1u << 16;
    static constexpr std::size_t ALIGN = 16;

    struct Hdr {
        std::size_t size;
        std::size_t is_free;
        Hdr* prev;
        Hdr* next;
    };

    static_assert(sizeof(Hdr) == 32, "Header must be 32 bytes");

    alignas(ALIGN) unsigned char arena[ARENA_SIZE];
    Hdr* head;

    static std::size_t alignUp(std::size_t n) {
        return (((n + ALIGN - 1) / ALIGN) * ALIGN);
    }

public:
    Allocator() {
        head = reinterpret_cast<Hdr*>(arena);
        head->size = ARENA_SIZE - sizeof(Hdr);
        head->is_free = 1;
        head->prev = nullptr;
        head->next = nullptr;
    }

    Allocator(const Allocator&) = delete;
    Allocator& operator=(const Allocator&) = delete;

    void* allocate(std::size_t n) {
        if (n == 0)
            return nullptr;

        n = alignUp(n);

        for (Hdr* b = head; b; b = b->next) {
            if (!b->is_free || b->size < n)
                continue;

            if (b->size >= n + sizeof(Hdr) + ALIGN) {
                Hdr* r = reinterpret_cast<Hdr*>(
                    reinterpret_cast<unsigned char*>(b + 1) + n
                );

                r->size = b->size - n - sizeof(Hdr);
                r->is_free = 1;
                r->prev = b;
                r->next = b->next;

                if (b->next)
                    b->next->prev = r;

                b->next = r;
                b->size = n;
            }

            b->is_free = 0;
            return b + 1;
        }

        return nullptr;
    }

    void deallocate(void* p) {
        if (!p)
            return;

        Hdr* b = static_cast<Hdr*>(p) - 1;

        assert(!b->is_free && "double free");

        b->is_free = 1;

        if (b->next && b->next->is_free) {
            b->size += sizeof(Hdr) + b->next->size;
            b->next = b->next->next;

            if (b->next)
                b->next->prev = b;
        }

        if (b->prev && b->prev->is_free) {
            b->prev->size += sizeof(Hdr) + b->size;
            b->prev->next = b->next;

            if (b->next)
                b->next->prev = b->prev;
        }
    }

    std::size_t freeBlocks() const {
        std::size_t c = 0;

        for (Hdr* b = head; b; b = b->next) {
            c += b->is_free;
        }

        return c;
    }

    bool fullyMerged() const {
        return head->is_free &&
               head->next == nullptr &&
               head->size == ARENA_SIZE - sizeof(Hdr);
    }

    static constexpr std::size_t arenaSize() {
        return ARENA_SIZE;
    }

    static constexpr std::size_t alignment() {
        return ALIGN;
    }
};

int main() {
    Allocator al;

    char* a = static_cast<char*>(al.allocate(100));
    char* b = static_cast<char*>(al.allocate(200));
    char* c = static_cast<char*>(al.allocate(50));

    assert(a && b && c);

    assert(
        reinterpret_cast<std::uintptr_t>(a) %
        Allocator::alignment() == 0
    );

    assert(
        reinterpret_cast<std::uintptr_t>(b) %
        Allocator::alignment() == 0
    );

    std::memset(a, 'A', 100);
    std::memset(b, 'B', 200);
    std::memset(c, 'C', 50);

    al.deallocate(b);
    assert(al.freeBlocks() == 2);

    al.deallocate(a);
    assert(al.freeBlocks() == 2);

    al.deallocate(c);
    assert(al.freeBlocks() == 1);
    assert(al.fullyMerged());

    void* big = al.allocate(Allocator::arenaSize());
    assert(big == nullptr);

    std::cout << "malloc/free OK\n";

    return 0;
}
