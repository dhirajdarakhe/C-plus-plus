## AddressSanitizer (ASan): compile time and runtime

### Theory

C++ doesn't check whether a pointer still refers to valid memory. A use-after-free or buffer overflow may crash much later, or silently give wrong results. ASan is a tool in GCC, Clang and MSVC that catches such errors **at the moment of the bad access**.

It works by keeping a record of which bytes are legal to use, called **shadow memory** (1 shadow byte per 8 application bytes), and checking that record before memory accesses.

### Compile time

When you add `-fsanitize=address`, the compiler inserts extra machine instructions before the memory accesses that need checking, and adds poisoned **redzones** around stack and global variables. Your source file stays as it is.

### Runtime

The ASan runtime library (`libasan` or `compiler-rt`) is linked into your program. It sets up shadow memory, replaces `new`/`delete` and `malloc`/`free`, adds redzones around heap blocks, and prints error reports.

### Code

```cpp
#include <iostream>

int main() {
    int* p = new int(10);    // memory marked valid
    delete p;                // memory marked freed
    std::cout << *p << '\n'; // use-after-free
}
```

Conceptually, the compiled program does this before reading `*p`:

```cpp
if (shadow_says_bad(p, 4))       // inserted check (pseudocode)
    __asan_report_load4(p);      // report and stop
```

Compile and run:

```bash
g++ -g -fsanitize=address -fno-omit-frame-pointer main.cpp -o app
./app
```

The report names the error `heap-use-after-free` and shows where the memory was **accessed**, **freed** and **allocated**.

### Points to remember

- Use the flag when both compiling and linking.
- It only finds errors on code paths that actually run.
- It doesn't detect uninitialised reads (use MSan) or data races (use TSan).
- It slows the program by roughly 2× and uses more memory, so use it in debug and CI builds.
- With custom memory pools, you need to poison and unpoison slots yourself.