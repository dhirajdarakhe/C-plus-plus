// bits.cpp : padding, packed, endianness, nibble swap, popcount, byte packing
#include <cstddef>
#include <cstdint>
#include <cstring>
#include <cassert>
#include <iostream>

struct Bad  { char a; int b; char c; };                        // 12 bytes
struct Good { int b; char a; char c; };                        // 8 bytes
struct __attribute__((packed)) Pk { char a; int b; char c; };  // 6 bytes (GCC/Clang), b is MISALIGNED

static_assert(sizeof(Bad)  == 12, "unexpected padding");
static_assert(sizeof(Good) == 8,  "unexpected padding");
static_assert(sizeof(Pk)   == 6,  "packed should have no padding");

bool is_little_endian() {
    std::uint16_t x = 1;
    unsigned char c;
    std::memcpy(&c, &x, 1);                // look at the first byte in memory
    return c == 1;
}

std::uint32_t swap32(std::uint32_t x) {    // host <-> network order by hand
    return (x >> 24) |
           ((x >> 8)  & 0x0000FF00u) |
           ((x << 8)  & 0x00FF0000u) |
           (x << 24);
}

std::uint32_t swap_adjacent_nibbles(std::uint32_t x) {   // 0x12345678 -> 0x21436587
    return ((x & 0xF0F0F0F0u) >> 4) | ((x & 0x0F0F0F0Fu) << 4);
}

int popcount_kernighan(std::uint32_t x) {  // O(number of set bits)
    int c = 0;
    while (x) { x &= x - 1; c++; }         // clears the lowest set bit
    return c;
}

std::uint64_t pack_be(const std::uint8_t* b) {           // 8 bytes -> one 64-bit value
    std::uint64_t v = 0;
    for (int i = 0; i < 8; i++) v = (v << 8) | b[i];
    return v;
}

std::uint32_t read_be32(const std::uint8_t* p) {         // safe unaligned parse of a wire header
    return (static_cast<std::uint32_t>(p[0]) << 24) |
           (static_cast<std::uint32_t>(p[1]) << 16) |
           (static_cast<std::uint32_t>(p[2]) << 8)  |
            static_cast<std::uint32_t>(p[3]);
}

int main() {
    std::cout << "Bad=" << sizeof(Bad) << " Good=" << sizeof(Good) << " Pk=" << sizeof(Pk)
              << " | offsetof(Bad,b)=" << offsetof(Bad, b)
              << " offsetof(Bad,c)=" << offsetof(Bad, c) << "\n";

    assert(is_little_endian());            // true on x86-64 and ARM64 Linux
    assert(swap32(0x12345678u) == 0x78563412u);
    assert(swap_adjacent_nibbles(0x12345678u) == 0x21436587u);
    assert(popcount_kernighan(0) == 0);
    assert(popcount_kernighan(0xFFFFFFFFu) == 32);
    assert(popcount_kernighan(0x80000001u) == 2);

    std::uint8_t buf[8] = {0x01,0x02,0x03,0x04,0x05,0x06,0x07,0x08};
    assert(pack_be(buf) == 0x0102030405060708ULL);
    assert(read_be32(buf + 1) == 0x02030405u);   // unaligned offset, no UB

    std::cout << "bits OK\n";
}

