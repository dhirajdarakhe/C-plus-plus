#include <iostream>
#include <vector>
#include <cmath>
#include <algorithm>
#include <stdexcept>
#include <numeric>

using namespace std;

// --- FILE SYSTEM CONSTANTS (Based on /Users/dhirajdarakhe/CF-LC/Dhirax_thread_in_CPPfile_system_problem.md) ---
const uint32_t DISK_SIZE_MB = 256;
const uint32_t BLOCK_SIZE_KB = 4;
const uint32_t MAX_INODES = 1024;
const uint32_t POINTERS_PER_BLOCK = 1024; // 4KB / 4 Bytes per address = 1024
const uint32_t NULL_POINTER = 0; // Index 0 reserved for null/unallocated pointer

// Total blocks in the simulated file system (256 MB / 4 KB)
const uint32_t TOTAL_BLOCKS = (DISK_SIZE_MB * 1024 * 1024) / (BLOCK_SIZE_KB * 1024);

// Index ranges
const uint32_t DIRECT_BLOCKS = 8;
const uint32_t SINGLE_INDIRECT_BLOCKS = POINTERS_PER_BLOCK; // 1024 blocks
const uint32_t DOUBLE_INDIRECT_BLOCKS = POINTERS_PER_BLOCK * POINTERS_PER_BLOCK; // 1,048,576 blocks

// Logical Block Index Boundaries
const uint32_t SINGLE_INDIRECT_START = DIRECT_BLOCKS; // 8
const uint32_t DOUBLE_INDIRECT_START = SINGLE_INDIRECT_START + SINGLE_INDIRECT_BLOCKS; // 1032

/**
 * @brief Represents the file metadata structure (Index Node).
 * This is the core data structure for Part 2.
 */
struct Inode {
    // 8 Direct Pointers
    uint32_t direct_pointers[DIRECT_BLOCKS] = {NULL_POINTER};

    // 1 Single Indirect Pointer (points to a block containing 1024 data block pointers)
    uint32_t single_indirect_ptr = NULL_POINTER;

    // 1 Double Indirect Pointer (points to a block containing 1024 single-indirect pointers)
    uint32_t double_indirect_ptr = NULL_POINTER;

    uint32_t file_size = 0;
};

/**
 * @brief Simple File System Class containing all management logic.
 */
class SimpleFS {
private:
    // --- Part 1: Allocation Management ---

    // Bitmaps (false = free, true = used). Indexed from 1 to N.
    // Index 0 is unused or reserved.
    vector<bool> inode_bitmap;
    vector<bool> block_bitmap;

    // --- Part 2: Disk Simulation ---

    // Array of Inodes
    vector<Inode> inode_table;

    // Simulated Block Storage (where data and pointer blocks live)
    // We use a vector of vectors of pointers to simulate the content of a block.
    // Index i contains the 1024 pointers (or data) of physical block i.
    // For simplicity, all blocks store POINTERS_PER_BLOCK of uint32_t.
    vector<vector<uint32_t>> block_storage;

    /**
     * @brief Finds and returns the index of the first free slot in a bitmap.
     * @param bitmap The vector<bool> to search.
     * @return The 1-based index of the free slot.
     * @throws runtime_error if no free space is available.
     */
    uint32_t find_free_index(vector<bool>& bitmap) {
        // Start search from index 1 (index 0 is reserved/unused)
        for (uint32_t i = 1; i < bitmap.size(); ++i) {
            if (!bitmap[i]) {
                bitmap[i] = true; // Mark as used
                return i;
            }
        }
        throw runtime_error("Error: Storage capacity exhausted (no free index).");
    }

public:
    SimpleFS() {
        // Initialize bitmaps and tables
        inode_bitmap.resize(MAX_INODES + 1, false); // +1 because we use 1-based indexing
        inode_table.resize(MAX_INODES + 1);

        block_bitmap.resize(TOTAL_BLOCKS + 1, false);
        // Initialize all blocks as empty vectors of pointers
        block_storage.resize(TOTAL_BLOCKS + 1, vector<uint32_t>(POINTERS_PER_BLOCK, NULL_POINTER));
    }

    // --- Part 1 Implementations ---

    uint32_t allocate_inode() {
        return find_free_index(inode_bitmap);
    }

    void free_inode(uint32_t inode_index) {
        if (inode_index > 0 && inode_index <= MAX_INODES && inode_bitmap[inode_index]) {
            inode_bitmap[inode_index] = false;
        } else {
            throw invalid_argument("Invalid or already free inode index.");
        }
    }

    uint32_t allocate_block() {
        return find_free_index(block_bitmap);
    }

    void free_block(uint32_t block_index) {
        if (block_index > 0 && block_index <= TOTAL_BLOCKS && block_bitmap[block_index]) {
            block_bitmap[block_index] = false;
        } else {
            throw invalid_argument("Invalid or already free block index.");
        }
    }

    // --- Part 2 Implementation (The Algorithm Challenge) ---

    /**
     * @brief Retrieves the physical block index for a given logical block index.
     * This is the core traversal logic for the Inode structure.
     * @param inode_idx The index of the file's Inode.
     * @param logical_block_index The sequential index of the block within the file (0, 1, 2, ...).
     * @return The physical disk block index (uint32_t > 0).
     * @throws runtime_error if the block is unallocated or index is out of bounds.
     */
    uint32_t get_physical_block(uint32_t inode_idx, uint32_t logical_block_index) {
        if (inode_idx == NULL_POINTER || inode_idx > MAX_INODES || !inode_bitmap[inode_idx]) {
            throw invalid_argument("Invalid Inode index or unallocated file.");
        }

        Inode& inode = inode_table[inode_idx];

        // 1. Direct Pointers (Indices 0 to 7)
        if (logical_block_index < SINGLE_INDIRECT_START) {
            uint32_t physical_block = inode.direct_pointers[logical_block_index];
            if (physical_block == NULL_POINTER) throw runtime_error("Direct block unallocated.");
            return physical_block;
        }

        // 2. Single Indirect Pointer (Indices 8 to 1031)
        else if (logical_block_index < DOUBLE_INDIRECT_START) {
            // Check if the Single Indirect Block itself is allocated
            if (inode.single_indirect_ptr == NULL_POINTER) {
                throw runtime_error("Single Indirect Block pointer is NULL.");
            }

            // Calculate the offset within the Single Indirect Block
            uint32_t offset = logical_block_index - SINGLE_INDIRECT_START;

            // Retrieve the data block address from the pointer block
            uint32_t single_indirect_block_idx = inode.single_indirect_ptr;
            uint32_t physical_block = block_storage[single_indirect_block_idx][offset];

            if (physical_block == NULL_POINTER) throw runtime_error("Single Indirect data block unallocated.");
            return physical_block;
        }

        // 3. Double Indirect Pointer (Indices 1032 and higher)
        else {
            if (inode.double_indirect_ptr == NULL_POINTER) {
                throw runtime_error("Double Indirect Block pointer is NULL.");
            }

            // Calculate the logical index relative to the Double Indirect start (1032)
            uint32_t relative_index = logical_block_index - DOUBLE_INDIRECT_START;

            // P1 Index: Index into the Double Indirect Block (points to a Single Indirect Block)
            uint32_t p1_index = relative_index / POINTERS_PER_BLOCK;

            // P2 Offset: Index into the Single Indirect Block (points to a Data Block)
            uint32_t p2_offset = relative_index % POINTERS_PER_BLOCK;

            // Step 1: Read the Double Indirect Block
            uint32_t double_indirect_block_idx = inode.double_indirect_ptr;
            uint32_t single_indirect_block_idx = block_storage[double_indirect_block_idx][p1_index];

            if (single_indirect_block_idx == NULL_POINTER) {
                throw runtime_error("Double Indirect pointer (Level 1) is NULL.");
            }

            // Step 2: Read the Single Indirect Block
            uint32_t physical_block = block_storage[single_indirect_block_idx][p2_offset];

            if (physical_block == NULL_POINTER) throw runtime_error("Double Indirect data block unallocated (Level 2).");
            return physical_block;
        }
    }

    /**
     * @brief Helper function to set a pointer, allocating a block if needed.
     * This is needed to populate the Inode and intermediate blocks for testing.
     * @param inode_idx The index of the inode to modify.
     * @param logical_block_index The logical position of the block to set.
     * @param physical_block The actual physical block index to point to.
     */
    void set_physical_block(uint32_t inode_idx, uint32_t logical_block_index, uint32_t physical_block) {
        if (inode_idx == NULL_POINTER || inode_idx > MAX_INODES || !inode_bitmap[inode_idx]) {
            throw invalid_argument("Invalid Inode index.");
        }
        Inode& inode = inode_table[inode_idx];

        // 1. Direct Pointers
        if (logical_block_index < SINGLE_INDIRECT_START) {
            inode.direct_pointers[logical_block_index] = physical_block;
        }

        // 2. Single Indirect Pointer
        else if (logical_block_index < DOUBLE_INDIRECT_START) {
            if (inode.single_indirect_ptr == NULL_POINTER) {
                inode.single_indirect_ptr = allocate_block(); // Allocate the pointer block
            }
            uint32_t offset = logical_block_index - SINGLE_INDIRECT_START;
            uint32_t single_indirect_block_idx = inode.single_indirect_ptr;
            block_storage[single_indirect_block_idx][offset] = physical_block;
        }

        // 3. Double Indirect Pointer
        else {
            if (inode.double_indirect_ptr == NULL_POINTER) {
                inode.double_indirect_ptr = allocate_block(); // Allocate the double indirect block
            }

            uint32_t relative_index = logical_block_index - DOUBLE_INDIRECT_START;
            uint32_t p1_index = relative_index / POINTERS_PER_BLOCK;
            uint32_t p2_offset = relative_index % POINTERS_PER_BLOCK;

            uint32_t double_indirect_block_idx = inode.double_indirect_ptr;
            
            // Allocate the Single Indirect Block if the pointer is NULL
            if (block_storage[double_indirect_block_idx][p1_index] == NULL_POINTER) {
                 block_storage[double_indirect_block_idx][p1_index] = allocate_block();
            }

            uint32_t single_indirect_block_idx = block_storage[double_indirect_block_idx][p1_index];
            block_storage[single_indirect_block_idx][p2_offset] = physical_block;
        }
    }

    void print_stats() const {
        cout << "\n--- SimpleFS Statistics ---" << endl;
        long used_blocks = std::count(block_bitmap.begin(), block_bitmap.end(), true);
        long used_inodes = std::count(inode_bitmap.begin(), inode_bitmap.end(), true);

        cout << "Total Blocks: " << TOTAL_BLOCKS << " (" << DISK_SIZE_MB << " MB)" << endl;
        cout << "Used Blocks:  " << used_blocks << endl;
        cout << "Free Blocks:  " << TOTAL_BLOCKS - used_blocks << endl;
        cout << "Used Inodes:  " << used_inodes << " / " << MAX_INODES << endl;
        cout << "---------------------------\n" << endl;
    }
};

// --- Test Driver Function ---
void run_test_case(SimpleFS& fs, const string& test_name, uint32_t logical_index, uint32_t expected_physical_block, uint32_t inode_idx) {
    try {
        uint32_t retrieved_block = fs.get_physical_block(inode_idx, logical_index);
        cout << "[ " << test_name << " ] Logical Index " << logical_index 
             << " -> Physical Block " << retrieved_block;
        
        if (retrieved_block == expected_physical_block) {
            cout << " [PASS]" << endl;
        } else {
            cout << " [FAIL] Expected " << expected_physical_block << endl;
        }
    } catch (const exception& e) {
        cout << "[ " << test_name << " ] Logical Index " << logical_index << " -> Caught Exception: " << e.what() << " [EXPECTED FAIL]" << endl;
    }
}


int main() {
    SimpleFS fs;
    cout << "Initializing SimpleFS with " << TOTAL_BLOCKS << " blocks (Index 1 to " << TOTAL_BLOCKS << ")" << endl;

    // --- SETUP: Allocate Inode and Blocks for a file (Simulated Write) ---
    cout << "\n--- STEP 1: Allocating File and Blocks ---" << endl;
    
    // Allocate Inode for the new file
    uint32_t file_inode = fs.allocate_inode();
    cout << "Allocated Inode Index: " << file_inode << endl;

    // Allocate blocks to cover all three pointer regions
    // We manually map logical index (L) to a known physical block (P) for verification.
    uint32_t L_direct = 5;      // Logical Index 5
    uint32_t P_direct = fs.allocate_block(); 
    fs.set_physical_block(file_inode, L_direct, P_direct);
    cout << "Direct Pointer (L=" << L_direct << ") set to P=" << P_direct << endl;

    uint32_t L_single = SINGLE_INDIRECT_START + 100; // Logical Index 8 + 100 = 108
    uint32_t P_single = fs.allocate_block();
    fs.set_physical_block(file_inode, L_single, P_single);
    cout << "Single Indirect Pointer (L=" << L_single << ") set to P=" << P_single << endl;
    
    // The Double Indirect setup is complex and should be implemented for the test
    // We will test the first block of the double indirect section (P1 index 0, P2 offset 0)
    uint32_t L_double = DOUBLE_INDIRECT_START; // Logical Index 1032
    uint32_t P_double = fs.allocate_block();
    fs.set_physical_block(file_inode, L_double, P_double);
    cout << "Double Indirect Pointer (L=" << L_double << ") set to P=" << P_double << endl;

    fs.print_stats();

    // --- STEP 2: Testing get_physical_block (Simulated Read) ---
    cout << "\n--- STEP 2: Testing Block Traversal Logic ---" << endl;

    // A. Test Direct Pointer Access
    run_test_case(fs, "DIRECT_TEST", L_direct, P_direct, file_inode);

    // B. Test Single Indirect Pointer Access
    run_test_case(fs, "SINGLE_TEST", L_single, P_single, file_inode);

    // C. Test Double Indirect Pointer Access (First Block)
    run_test_case(fs, "DOUBLE_TEST (L=1032)", L_double, P_double, file_inode);

    // D. Test an unallocated block in the single indirect range
    run_test_case(fs, "UNALLOCATED TEST", SINGLE_INDIRECT_START, NULL_POINTER, file_inode);
    
    // --- STEP 3: Cleanup and Freeing Resources ---
    cout << "\n--- STEP 3: Cleaning Up ---" << endl;
    
    // Clean up the main data blocks (we don't clean up the intermediate pointer blocks here for simplicity)
    fs.free_block(P_direct);
    fs.free_block(P_single);
    fs.free_block(P_double);
    fs.free_inode(file_inode);
    cout << "Freed Inode " << file_inode << " and associated data blocks." << endl;
    
    fs.print_stats();

    return 0;
}