// cutils.cpp : memmove + atoi (LeetCode-8 semantics)
#include <cstddef>
#include <cstdint>
#include <climits>
#include <cstring>
#include <cassert>
#include <iostream>

void* my_memcpy(void* dst, const void* src, size_t n) {
    unsigned char* d = static_cast<unsigned char*>(dst);
    const unsigned char* s = static_cast<const unsigned char*>(src);
    while (n--) *d++ = *s++;
    return dst;
}

void* my_memmove(void* dst, const void* src, std::size_t n) {
    auto* d = static_cast<unsigned char*>(dst);
    auto* s = static_cast<const unsigned char*>(src);

    if (d == s || n == 0) return dst;            // nothing to do

    // compare as integers: comparing unrelated pointers with < is undefined behavior
    auto di = reinterpret_cast<std::uintptr_t>(d);
    auto si = reinterpret_cast<std::uintptr_t>(s);

    if (di < si || di >= si + n) {
        while (n--) *d++ = *s++;                 // forward is safe
    } else {
        d += n; s += n;
        while (n--) *--d = *--s;                 // backward, dst overlaps tail of src
    }
    return dst;
}

// Remember:

// d = address as a pointer.

// di = address as an integer.

// *d = actual data stored at that address.

int my_atoi(const char* s) {
    // 1) skip leading whitespace
    while (*s == ' ' || *s == '\t' || *s == '\n' ||
           *s == '\v' || *s == '\f' || *s == '\r') s++;

    // 2) read one optional sign
    int sign = 1;
    if (*s == '+' || *s == '-') {
        if (*s == '-') sign = -1;
        s++;
    }

    // 3) read digits, checking overflow BEFORE multiplying
    int res = 0;
    while (*s >= '0' && *s <= '9') {
        int d = *s - '0';
        if (res > (INT_MAX - d) / 10)
            return sign == 1 ? INT_MAX : INT_MIN;   // clamp
        res = res * 10 + d;
        s++;
    }
    return sign * res;                           // 4) stop at first non-digit
}

int main() {
    char buf[16] = "abcdefghij";
    my_memmove(buf + 2, buf, 6);                 // dst > src, overlap -> backward
    assert(std::memcmp(buf, "ababcdefij", 10) == 0);

    char b2[16] = "abcdefghij";
    my_memmove(b2, b2 + 2, 6);                   // dst < src, overlap -> forward
    assert(std::memcmp(b2, "cdefghghij", 10) == 0);

    assert(my_atoi("42") == 42);
    assert(my_atoi("   -42") == -42);
    assert(my_atoi("4193 with words") == 4193);
    assert(my_atoi("words 987") == 0);
    assert(my_atoi("+7") == 7);
    assert(my_atoi("2147483647") == INT_MAX);
    assert(my_atoi("2147483648") == INT_MAX);    // clamp
    assert(my_atoi("-2147483648") == INT_MIN);   // exact
    assert(my_atoi("-91283472332") == INT_MIN);  // clamp
    assert(my_atoi("") == 0 && my_atoi("-") == 0);

    std::cout << "memmove/atoi OK\n";
}