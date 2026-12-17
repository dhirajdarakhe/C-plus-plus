
// ============================================================
// malloc.cpp
// Custom Memory Allocator
//
// Features:
// 1. Fixed-size memory arena (64 KB)
// 2. First Fit allocation strategy
// 3. Memory alignment (16 bytes)
// 4. Block splitting during allocation
// 5. Block coalescing during deallocation
//
// IMPORTANT:
// This is a learning implementation of a memory allocator.
// It is not a production-ready replacement for malloc/free.
// ============================================================

#include <cstddef>    // std::size_t
#include <cstdint>    // std::uintptr_t
#include <cstring>    // std::memset
#include <cassert>    // assert()
#include <iostream>


class Allocator {

    // ========================================================
    // 1. CONSTANTS
    // ========================================================

    // static:
    // The constant belongs to the class, not individual objects.
    //
    // constexpr:
    // The value is known at compile time and cannot be changed.
    //
    // 1u << 16 means:
    // 1 shifted left by 16 positions = 2^16 = 65536 bytes.
    //
    // Instead of allocating and freeing many small objects one by one, 
    // memory is taken from a larger pre-allocated block called an arena.
    //
    // Therefore, our arena has 64 KB of memory.

    static constexpr std::size_t ARENA_SIZE = 1u << 16;


    // We want every allocated payload address to be
    // divisible by 16.
    //
    // Why?
    // Proper alignment is important for efficient and
    // correct memory access.
    //
    // 16-byte alignment means:
    // Address % 16 == 0
    //
    // Examples:
    // 0x1000 -> aligned
    // 0x1010 -> aligned
    // 0x1008 -> NOT aligned

    static constexpr std::size_t ALIGN = 16;


    // ========================================================
    // 2. HEADER STRUCTURE
    // ========================================================

    // Every memory block contains:
    //
    // +----------------------+----------------------+
    // |        HEADER        |       PAYLOAD        |
    // +----------------------+----------------------+
    //
    // HEADER stores information about the block.
    // PAYLOAD is the actual memory given to the user.

    struct Hdr {

        std::size_t size;
        // Number of payload bytes in this block.
        //
        // Example:
        // If size = 112, this block has 112 payload bytes.
        //
        // Header bytes are NOT included in this value.


        std::size_t is_free;
        // 1 = Block is FREE.
        // 0 = Block is ALLOCATED / USED.


        Hdr* prev;
        // Pointer to the previous physical memory block.


        Hdr* next;
        // Pointer to the next physical memory block.
        //
        // Together, prev and next create a doubly linked list.
    };


    // On a typical 64-bit system (LP64):
    //
    // size     = 8 bytes
    // is_free  = 8 bytes
    // prev     = 8 bytes
    // next     = 8 bytes
    //
    // Total    = 32 bytes.
    //
    // static_assert checks this at COMPILE TIME.
    // If the header is not 32 bytes, compilation fails.
    //
    // Why 32 bytes?
    // Because 32 is divisible by 16.
    // This helps maintain 16-byte payload alignment.

    static_assert(sizeof(Hdr) == 32,
                  "Header must be 32 bytes");


    // ========================================================
    // 3. MEMORY ARENA
    // ========================================================

    // This is our actual 64 KB memory pool.
    //
    // unsigned char:
    // Each element represents exactly 1 byte.
    //
    // alignas(ALIGN):
    // Tells the compiler to align the STARTING ADDRESS
    // of this array to a 16-byte boundary.
    //
    // Example:
    // 0x1000 -> valid starting address
    // 0x1008 -> invalid starting address
    //
    // Why is this necessary?
    // Every block's payload must start at a 16-byte
    // aligned address.
    //
    // Since:
    // Header size = 32 bytes
    // Alignment   = 16 bytes
    //
    // And the arena itself starts at a 16-byte aligned
    // address, the first payload will also be aligned.

    alignas(ALIGN) unsigned char arena[ARENA_SIZE];


    // Points to the FIRST block in our linked list.
    //
    // Initially, the entire arena is represented
    // by one large free block.

    Hdr* head;


    // ========================================================
    // 4. ALIGNMENT HELPER
    // ========================================================

    static std::size_t alignUp(std::size_t n) {

        // Rounds n UP to the nearest multiple of 16.
        //
        // Examples:
        // 1   -> 16
        // 15  -> 16
        // 16  -> 16
        // 17  -> 32
        // 50  -> 64
        // 100 -> 112
        // 200 -> 208
        //
        // Formula:
        //
        // (n + ALIGN - 1) & ~(ALIGN - 1)
        //
        // This bitwise formula works because ALIGN is
        // a power of two.
        //
        // Note: Very large n values could overflow.
        // A production allocator should check this.

        // return (n + ALIGN - 1) & ~(ALIGN - 1); 
        return (((n + ALIGN - 1) / (ALIGN)) * ALIGN);
    }


public:

    // ========================================================
    // 5. CONSTRUCTOR
    // ========================================================

    Allocator() {

        // arena is an array of unsigned char.
        //
        // But we want to interpret its starting address
        // as a pointer to our Hdr structure.
        //
        // reinterpret_cast:
        // Converts the pointer type.
        // It does NOT change the actual address.
        //
        // arena starts at some address, say 0x1000.
        //
        // head will point to that same address,
        // but now as an Hdr*.

        head = reinterpret_cast<Hdr*>(arena);


        // Initially, the entire arena is ONE FREE BLOCK.
        //
        // Total arena = 65536 bytes
        // Header      = 32 bytes
        // Payload     = 65504 bytes

        head->size = ARENA_SIZE - sizeof(Hdr);

        head->is_free = 1;


        // No previous or next block exists initially.

        head->prev = nullptr;
        head->next = nullptr;
    }


    // ========================================================
    // 6. DISABLE COPYING
    // ========================================================

    // The allocator's head pointer points inside its own arena.
    //
    // If we copy an Allocator object, the copied head pointer
    // would still point to the ORIGINAL object's arena.
    //
    // That would break the allocator.
    //
    // Therefore, copying is disabled.

    Allocator(const Allocator&) = delete;

    Allocator& operator=(const Allocator&) = delete;


    // ========================================================
    // 7. ALLOCATE FUNCTION
    // ========================================================

    // allocate(n):
    // Finds a free block and returns a pointer to its payload.
    //
    // void*:
    // Generic pointer type. It can represent an address
    // without specifying the data type.

    void* allocate(std::size_t n) {

        // Step 1:
        // Zero-byte allocation returns nullptr.

        if (n == 0)
            return nullptr;


        // Step 2:
        // Round requested memory size to a multiple of 16.
        //
        // Example:
        // allocate(100)
        // 100 becomes 112.
        //
        // This ensures the next block's header and payload
        // can maintain the required alignment.

        n = alignUp(n);


        // Step 3:
        // FIRST FIT STRATEGY.
        //
        // Start from head and traverse the linked list.
        //
        // b = head      -> First block
        // b = b->next   -> Next block
        //
        // Stop when b becomes nullptr.

        for (Hdr* b = head; b; b = b->next) {


            // If the block is already occupied, skip it.
            //
            // If the block is too small, skip it.
            //
            // Continue searching for the first suitable
            // free block.

            if (!b->is_free || b->size < n)
                continue;


            // =================================================
            // STEP 4: SPLIT THE BLOCK
            // =================================================

            // Suppose:
            //
            // Existing free payload = 1000 bytes
            // Requested payload     = 200 bytes
            // Header                = 32 bytes
            //
            // We can split the existing block into:
            //
            // [OLD HEADER][200 USED][NEW HEADER][FREE SPACE]
            //
            // Remaining payload:
            // 1000 - 200 - 32 = 768 bytes.
            //
            // Why do we require ALIGN extra bytes?
            // We don't want to create a useless free block
            // that cannot hold at least 16 payload bytes.

            if (b->size >= n + sizeof(Hdr) + ALIGN) {


                // -------------------------------------------------
                // UNDERSTANDING THIS IMPORTANT POINTER EXPRESSION
                // -------------------------------------------------

                Hdr* r = reinterpret_cast<Hdr*>(

                    reinterpret_cast<unsigned char*>(b + 1) + n

                );


                // Let's understand it step by step.
                //
                // Assume:
                // sizeof(Hdr) = 32 bytes
                //
                // Suppose b starts at address 0x1000.
                //
                // STEP A:
                //
                // b is Hdr*.
                //
                // b + 1 means move forward by ONE Hdr.
                //
                // Pointer arithmetic depends on pointer type.
                //
                // sizeof(Hdr) = 32 bytes.
                //
                // Therefore:
                //
                // b + 1 = 0x1000 + 32
                //       = 0x1020
                //
                // This is the beginning of the payload.
                //
                //
                // STEP B:
                //
                // reinterpret_cast<unsigned char*>(b + 1)
                //
                // Converts Hdr* into unsigned char*.
                //
                // The address DOES NOT CHANGE.
                //
                // Why unsigned char*?
                //
                // Because unsigned char represents 1 byte.
                // Pointer arithmetic on unsigned char* moves
                // exactly one byte for every +1.
                //
                //
                // STEP C:
                //
                // reinterpret_cast<unsigned char*>(b + 1) + n
                //
                // Now adding n moves forward by EXACTLY n bytes.
                //
                // Example:
                //
                // Payload starts at 0x1020.
                // n = 112 bytes.
                //
                // 0x1020 + 112 = 0x1090.
                //
                // 0x1090 is where our NEW HEADER must begin.
                //
                //
                // STEP D:
                //
                // reinterpret_cast<Hdr*>(...)
                //
                // Converts the calculated address back into Hdr*.
                //
                // We need Hdr* because we want to initialize
                // the new block's header at that location.
                //
                // In simple words:
                //
                // Old header -> Old payload -> New header.
                //
                // IMPORTANT C++ NOTE:
                // Pointer conversion alone does not construct
                // a Hdr object in raw storage. Correct object
                // lifetime management is needed in production
                // C++ code (for example, placement construction).


                // -------------------------------------------------
                // INITIALIZE THE NEW FREE BLOCK
                // -------------------------------------------------

                // Remaining payload size:
                //
                // Old payload - Allocated payload - New header
                //
                // Example:
                // 1000 - 200 - 32 = 768 bytes.

                r->size = b->size - n - sizeof(Hdr);


                // Newly created block is FREE.

                r->is_free = 1;


                // Previous block of new block is the old block.

                r->prev = b;


                // New block takes the old block's next pointer.

                r->next = b->next;


                // If an old next block exists,
                // update its previous pointer to the new block.

                if (b->next)
                    b->next->prev = r;


                // Connect old block to new block.

                b->next = r;


                // Old block now contains only requested payload.

                b->size = n;
            }


            // =================================================
            // STEP 5: MARK BLOCK AS ALLOCATED
            // =================================================

            b->is_free = 0;


            // Return the PAYLOAD address, not the header address.
            //
            // b is Hdr*.
            //
            // b + 1 moves forward by sizeof(Hdr) = 32 bytes.
            //
            // Therefore, b + 1 points to the beginning
            // of the payload.

            return b + 1;
        }


        // No suitable free block was found.

        return nullptr;
    }


    // ========================================================
    // 8. DEALLOCATE FUNCTION
    // ========================================================

    // Frees an allocated block and attempts to merge it
    // with adjacent free blocks.

    void deallocate(void* p) {


        // If nullptr is passed, do nothing.

        if (!p)
            return;


        // ----------------------------------------------------
        // RECOVER THE HEADER FROM THE PAYLOAD POINTER
        // ----------------------------------------------------

        // During allocation, we returned:
        //
        // return b + 1;
        //
        // So the user receives the payload address.
        //
        // Now we need to recover the original header.
        //
        // static_cast<Hdr*>(p):
        // Converts void* into Hdr*.
        //
        // - 1:
        // Moves backwards by sizeof(Hdr) = 32 bytes.
        //
        // Therefore, we recover the block's header.

        Hdr* b = static_cast<Hdr*>(p) - 1;


        // Check for double free.
        //
        // If is_free is already 1, the block is already free.
        //
        // assert fails if the condition is false.
        //
        // Note: Assertions can be disabled in release builds.
        // This is not complete protection against invalid frees.

        assert(!b->is_free && "double free");


        // Mark this block as FREE.

        b->is_free = 1;


        // ====================================================
        // STEP 1: COALESCE WITH NEXT BLOCK
        // ====================================================

        // Suppose:
        //
        // [A: USED] [B: FREE] [C: FREE]
        //
        // We free B.
        //
        // Now B and C are adjacent FREE blocks.
        //
        // We should merge them into one larger free block.

        if (b->next && b->next->is_free) {


            // IMPORTANT:
            //
            // b->size += sizeof(Hdr) + b->next->size;
            //
            // Why add sizeof(Hdr)?
            //
            // Suppose:
            //
            // Block B payload = 100 bytes
            // Block C header  = 32 bytes
            // Block C payload = 200 bytes
            //
            // After merging, C's header is no longer required.
            //
            // We now have only ONE header: B's header.
            //
            // C's old header memory can also become usable
            // payload memory.
            //
            // Therefore:
            //
            // New payload size = 100 + 32 + 200
            //                  = 332 bytes.

            b->size += sizeof(Hdr) + b->next->size;


            // Remove the next block from the linked list.
            //
            // Before:
            // A <-> B <-> C
            //
            // After:
            // A <-> B
            //
            // Here, b->next->next is the block after C.

            b->next = b->next->next;


            // If another block exists after the merged block,
            // update its previous pointer.
            //
            // This keeps the doubly linked list correct.

            if (b->next)
                b->next->prev = b;
        }


        // ====================================================
        // STEP 2: COALESCE WITH PREVIOUS BLOCK
        // ====================================================

        // Suppose:
        //
        // [A: FREE] [B: FREE] [C: USED]
        //
        // We are freeing B.
        //
        // Since A is also free, merge B into A.
        //
        // The previous block becomes the merged block.

        if (b->prev && b->prev->is_free) {


            // Same concept as above.
            //
            // Add:
            // Previous payload + Current header + Current payload
            //
            // The current block's header is reclaimed
            // as part of the previous block's payload.

            b->prev->size += sizeof(Hdr) + b->size;


            // Remove current block from the linked list.
            //
            // Before:
            // A <-> B <-> C
            //
            // After:
            // A <-> C

            b->prev->next = b->next;


            // Repair the previous pointer of the next block.

            if (b->next)
                b->next->prev = b->prev;
        }
    }


    // ========================================================
    // 9. HELPER: COUNT FREE BLOCKS
    // ========================================================

    std::size_t freeBlocks() const {

        std::size_t c = 0;


        // Traverse the complete linked list.

        for (Hdr* b = head; b; b = b->next) {

            // If is_free = 1, add 1.
            // If is_free = 0, add 0.

            c += b->is_free;
        }

        return c;
    }


    // ========================================================
    // 10. HELPER: CHECK WHETHER EVERYTHING IS MERGED
    // ========================================================

    bool fullyMerged() const {

        return head->is_free &&

               // No next block means only ONE block exists.

               head->next == nullptr &&

               // Entire original payload has been recovered.

               head->size == ARENA_SIZE - sizeof(Hdr);
    }


    // ========================================================
    // 11. PUBLIC HELPER FUNCTIONS
    // ========================================================

    // static constexpr:
    // These functions can be called using the class name.
    //
    // Example:
    // Allocator::arenaSize()
    // Allocator::alignment()

    static constexpr std::size_t arenaSize() {
        return ARENA_SIZE;
    }


    static constexpr std::size_t alignment() {
        return ALIGN;
    }
};


// ============================================================
// 12. MAIN FUNCTION: TEST OUR ALLOCATOR
// ============================================================

int main() {

    // Create allocator object.
    //
    // Constructor creates one large free block.

    Allocator al;


    // --------------------------------------------------------
    // ALLOCATION 1
    // --------------------------------------------------------

    char* a = static_cast<char*>(al.allocate(100));

    // 100 rounds up to 112 bytes.
    //
    // Allocator splits the original free block.
    //
    // [A: USED, 112] [REMAINING: FREE]


    // --------------------------------------------------------
    // ALLOCATION 2
    // --------------------------------------------------------

    char* b = static_cast<char*>(al.allocate(200));

    // 200 rounds up to 208 bytes.
    //
    // First Fit skips A and selects the remaining free block.
    //
    // [A: USED] [B: USED] [REMAINING: FREE]


    // --------------------------------------------------------
    // ALLOCATION 3
    // --------------------------------------------------------

    char* c = static_cast<char*>(al.allocate(50));

    // 50 rounds up to 64 bytes.
    //
    // [A: USED] [B: USED] [C: USED] [REMAINING: FREE]


    // Check that all allocations succeeded.

    assert(a && b && c);


    // ========================================================
    // 13. UNDERSTANDING ALIGNMENT ASSERTIONS
    // ========================================================

    // uintptr_t:
    // An unsigned integer type capable of holding a converted
    // pointer value, when this type is supported.
    //
    // reinterpret_cast<std::uintptr_t>(a):
    // Converts the pointer address into an integer value.
    //
    // % Allocator::alignment():
    // Checks the remainder when the address is divided by 16.
    //
    // == 0:
    // Means the address is divisible by 16.
    //
    // Therefore:
    // These assertions verify that returned payload addresses
    // are 16-byte aligned.
    //
    // Example:
    // 4096 % 16 = 0  -> PASS
    // 4104 % 16 = 8  -> FAIL

    assert(
        reinterpret_cast<std::uintptr_t>(a) %
        Allocator::alignment() == 0
    );

    assert(
        reinterpret_cast<std::uintptr_t>(b) %
        Allocator::alignment() == 0
    );


    // ========================================================
    // 14. WRITE DATA INTO ALLOCATED MEMORY
    // ========================================================

    // memset(destination, value, number_of_bytes)
    //
    // Fill allocated memory with a particular character.

    std::memset(a, 'A', 100);

    std::memset(b, 'B', 200);

    std::memset(c, 'C', 50);


    // ========================================================
    // 15. DEALLOCATE B
    // ========================================================

    al.deallocate(b);

    // Memory:
    //
    // [A: USED] [B: FREE] [C: USED] [TAIL: FREE]
    //
    // B cannot merge with A or C because both are USED.
    //
    // Free blocks:
    // B + TAIL = 2

    assert(al.freeBlocks() == 2);


    // ========================================================
    // 16. DEALLOCATE A
    // ========================================================

    al.deallocate(a);

    // Memory before coalescing:
    //
    // [A: FREE] [B: FREE] [C: USED] [TAIL: FREE]
    //
    // First, A merges with its NEXT block B.
    //
    // Result:
    //
    // [A+B: FREE] [C: USED] [TAIL: FREE]
    //
    // There are still TWO free blocks:
    // 1. Merged A+B
    // 2. TAIL

    assert(al.freeBlocks() == 2);


    // ========================================================
    // 17. DEALLOCATE C
    // ========================================================

    al.deallocate(c);

    // Before coalescing:
    //
    // [A+B: FREE] [C: FREE] [TAIL: FREE]
    //
    // STEP 1:
    // C merges with NEXT block (TAIL).
    //
    // [A+B: FREE] [C+TAIL: FREE]
    //
    // STEP 2:
    // C+TAIL merges with PREVIOUS block (A+B).
    //
    // FINAL:
    //
    // [ONE LARGE FREE BLOCK]
    //
    // Entire arena payload is recovered.

    assert(al.freeBlocks() == 1);

    assert(al.fullyMerged());


    // ========================================================
    // 18. TEST ALLOCATION FAILURE
    // ========================================================

    // Request 65536 bytes.
    //
    // But maximum available payload is only:
    //
    // 65536 - 32 = 65504 bytes.
    //
    // Also, the allocator requires proper alignment.
    //
    // Therefore, this request cannot succeed.

    void* big = al.allocate(Allocator::arenaSize());

    assert(big == nullptr);


    // ========================================================
    // 19. FINAL RESULT
    // ========================================================

    std::cout << "malloc/free OK\n";

    return 0;
}
