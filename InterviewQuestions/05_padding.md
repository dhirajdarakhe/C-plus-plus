# C/C++ Struct Padding and Alignment — Revision Notes

## 1. Basic Concepts

Before calculating struct size, remember:

| Data type | Size | Typical alignment |
|---|---:|---:|
| char | 1 byte | 1 byte |
| int | 4 bytes | 4 bytes |
| long long | 8 bytes | 8 bytes |

Assumption: Typical 64-bit Linux (GCC/Clang), using the usual ABI.

**What is alignment?**

Alignment means a variable should start at a memory address that is a multiple of its alignment requirement.

For example:
- `char` can start at any address.
- `int` should start at an offset divisible by 4.
- `long long` should start at an offset divisible by 8.

Why?

Processors and compiler ABIs define alignment requirements to make memory access efficient and correct.

**What is padding?**

Padding means extra unused bytes added by the compiler between struct members or at the end of a structure to satisfy alignment requirements.

---

## 2. Example 1 — Struct with char, int, char

```c
struct Bad {
    char a;
    int b;
    char c;
};
```

### Step-by-step memory calculation

**Step 1: `char a`**

- `char` requires 1-byte alignment.
- It occupies offset 0.
- Size = 1 byte.

```text
Offset:  0
         [ a ]
```

**Step 2: `int b`**

- `int` requires 4-byte alignment.
- Current next available offset = 1.
- Offset 1 is NOT divisible by 4.
- Therefore, compiler adds 3 padding bytes.
- `int b` starts at offset 4.
- Size = 4 bytes.

```text
Offset:  0    1    2    3    4    5    6    7
       +----+----+----+----+----+----+----+----+
       | a  | P  | P  | P  |       int b       |
       +----+----+----+----+----+----+----+----+
```

**Step 3: `char c`**

- `char` requires 1-byte alignment.
- Next available offset = 8.
- Offset 8 is valid.
- `c` occupies offset 8.
- Size = 1 byte.

```text
Offset:  8
         [ c ]
```

**Step 4: Tail padding**

- Current total size = 9 bytes.
- Maximum alignment of the struct = 4 bytes.              <------------- This is IMPORTANT LINE
- Struct size must be a multiple of 4.
- 9 is not divisible by 4.
- Therefore, compiler adds 3 tail padding bytes.
- Final size = 12 bytes.

### Final memory layout

```text
Offset:
       0    1    2    3    4    5    6    7    8    9   10   11
     +----+----+----+----+----+----+----+----+----+----+----+----+
     | a  | P  | P  | P  |       int b       | c  | P  | P  | P  |
     +----+----+----+----+----+----+----+----+----+----+----+----+

       1 byte    3 bytes       4 bytes       1 byte   3 bytes

Total = 1 + 3 + 4 + 1 + 3 = 12 bytes
```

Here, `P` means padding.

---

## 3. Example 2 — Adding long long

Consider:

```c
struct Example {
    char a;
    int b;
    long long d;
    char c;
};
```

Remember:
- char = 1 byte, alignment = 1
- int = 4 bytes, alignment = 4
- long long = 8 bytes, alignment = 8

### Step-by-step calculation

**Step 1: char a**

- Starts at offset 0.
- Occupies 1 byte.
- Next available offset = 1.

**Step 2: int b**

- Requires 4-byte alignment.
- Offset 1 is not divisible by 4.
- Add 3 padding bytes.
- Starts at offset 4.
- Occupies offsets 4–7.

**Step 3: long long d**

- Requires 8-byte alignment.
- Next available offset = 8.
- 8 is divisible by 8.
- No padding required.
- Starts at offset 8.
- Occupies offsets 8–15.

**Step 4: char c**

- Requires 1-byte alignment.
- Starts at offset 16.
- Occupies 1 byte.
- Next available offset = 17.

**Step 5: Tail padding**

- Maximum alignment = 8 bytes.
- Current size = 17 bytes.
- 17 is not divisible by 8.
- Next multiple of 8 = 24.
- Add 7 bytes of tail padding.

### Final memory layout

```text
Offset:
       0    1    2    3    4    5    6    7
     +----+----+----+----+----+----+----+----+
     | a  | P  | P  | P  |       int b       |
     +----+----+----+----+----+----+----+----+

       8    9   10   11   12   13   14   15
     +----+----+----+----+----+----+----+----+
     |            long long d                |
     +----+----+----+----+----+----+----+----+

      16   17   18   19   20   21   22   23
     +----+----+----+----+----+----+----+----+
     | c  | P  | P  | P  | P  | P  | P  | P  |
     +----+----+----+----+----+----+----+----+
```

### Size calculation

| Member | Size |
|---|---:|
| char a | 1 |
| Padding before int | 3 |
| int b | 4 |
| long long d | 8 |
| char c | 1 |
| Tail padding | 7 |
| **Total** | **24 bytes** |

WHY 7 bytes of tail padding?

Because the maximum alignment requirement is 8 bytes.

The final struct size must be divisible by 8.

17 → 24 (next multiple of 8).

---

## 4. Example 3 — Optimize by rearranging members

Instead of:

```c
struct Example {
    char a;
    int b;
    long long d;
    char c;
};
```

Rearrange members:

```c
struct Optimized {
    long long d;
    int b;
    char a;
    char c;
};
```

### Step-by-step calculation

**Step 1: long long d**
- Starts at offset 0.
- Occupies 8 bytes (offsets 0–7).

**Step 2: int b**
- Next offset = 8.
- 8 is divisible by 4.
- No padding required.
- Occupies offsets 8–11.

**Step 3: char a**
- Starts at offset 12.
- Occupies 1 byte.

**Step 4: char c**
- Starts at offset 13.
- Occupies 1 byte.

**Step 5: Tail padding**
- Current size = 14 bytes.
- Maximum alignment = 8.
- Next multiple of 8 = 16.
- Add 2 padding bytes.

### Final memory layout

```text
Offset:
       0    1    2    3    4    5    6    7
     +----+----+----+----+----+----+----+----+
     |             long long d               |
     +----+----+----+----+----+----+----+----+

       8    9   10   11   12   13   14   15
     +----+----+----+----+----+----+----+----+
     |       int b       | a  | c  | P  | P  |
     +----+----+----+----+----+----+----+----+
```

Total = 8 + 4 + 1 + 1 + 2 = 16 bytes.

### Comparison

| Structure | Size |
|---|---:|
| Original ordering | 24 bytes |
| Optimized ordering | 16 bytes |
| Memory saved | 8 bytes |

We saved 8 bytes simply by rearranging the members!

---

## 5. General Rules for Calculating Struct Size

Follow these steps in an interview:

1. Start from offset 0.
2. Take the alignment requirement of the first member.
3. Before placing each member, check whether the current offset is divisible by its alignment.
4. If not, add padding until the offset becomes divisible by its alignment.
5. Add the member's size.
6. Repeat for all members.
7. Find the maximum alignment requirement among all members.
8. Add tail padding until total struct size is divisible by that maximum alignment.

### Formula for finding next aligned offset

```text
Padding = (Alignment - (CurrentOffset % Alignment)) % Alignment

NextOffset = CurrentOffset + Padding
```

Example:

Current offset = 5

Required alignment = 4

Padding = (4 - (5 % 4)) % 4
        = (4 - 1) % 4
        = 3

Next valid offset = 5 + 3 = 8

---

## 6. Important Interview Questions

**Q1. Why does the compiler add padding?**

To satisfy member alignment requirements and maintain the required struct alignment.

**Q2. Why is the struct size sometimes greater than the sum of member sizes?**

Because the compiler adds internal and tail padding.

**Q3. Why do we need tail padding?**

So that consecutive objects in an array of structures maintain proper alignment.

**Q4. How can we reduce struct size?**

Rearrange members, generally placing members with larger alignment requirements first.

**Q5. Does every 64-bit system have 8-byte alignment for long long?**

Not necessarily. Alignment is implementation and ABI dependent.

**Q6. How do we verify the actual size and offsets?**

Use:

```c
sizeof(struct Example);

offsetof(struct Example, a);
offsetof(struct Example, b);
offsetof(struct Example, d);
offsetof(struct Example, c);
```

Include:

```c
#include <stdio.h>
#include <stddef.h>
```

---

## 7. Small C Program for Practice

```c
#include <stdio.h>
#include <stddef.h>

struct Example {
    char a;
    int b;
    long long d;
    char c;
};

struct Optimized {
    long long d;
    int b;
    char a;
    char c;
};

int main() {
    printf("Example size = %zu\n", sizeof(struct Example));
    printf("Optimized size = %zu\n", sizeof(struct Optimized));

    printf("\nExample offsets:\n");
    printf("a = %zu\n", offsetof(struct Example, a));
    printf("b = %zu\n", offsetof(struct Example, b));
    printf("d = %zu\n", offsetof(struct Example, d));
    printf("c = %zu\n", offsetof(struct Example, c));

    printf("\nOptimized offsets:\n");
    printf("d = %zu\n", offsetof(struct Optimized, d));
    printf("b = %zu\n", offsetof(struct Optimized, b));
    printf("a = %zu\n", offsetof(struct Optimized, a));
    printf("c = %zu\n", offsetof(struct Optimized, c));

    return 0;
}
```

Expected output on the assumed ABI:

```text
Example size = 24
Optimized size = 16

Example offsets:
a = 0
b = 4
d = 8
c = 16

Optimized offsets:
d = 0
b = 8
a = 12
c = 13
```

**FINAL INTERVIEW TAKEAWAY**

Remember these three things:

1. Every member has an alignment requirement.
2. The compiler inserts padding to satisfy alignment.
3. Rearranging members can reduce memory usage.

Don't blindly memorize that a struct will always have a particular size. Calculate alignment and padding, then verify using `sizeof()` and `offsetof()`.

Note: The exact layout depends on the compiler and platform ABI. The examples above assume the stated typical Linux layout.