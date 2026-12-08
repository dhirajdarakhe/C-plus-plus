Let's build a small, complete C++ program to understand `unordered_map`**, custom hashing,&#x20;**`string_view`**,&#x20;**`is_transparent`**, and&#x20;**`std::equal_to<>`.

These concepts are useful in your Live Event bitmap code because they let you search an `unordered_map` using a `string_view` without creating a temporary `std::string`.

We'll understand it in this order:

1. Normal `unordered_map` lookup.
2. Why we need a custom hash.
3. What `std::string_view` means.
4. What `is_transparent = void` does.
5. Why we use `std::equal_to<>`.
6. Why `find(std::string_view(...))` works.
7. Complete program with comments and output.

# **1. First understand the actual problem**

Suppose we have an unordered map:

```
unordered_map<string, int> mp;

mp["cricket"] = 100;
mp["football"] = 200;
```

Now we want to search for `"cricket"`.

```
string key = "cricket";

auto it = mp.find(key);
```

This works.

But imagine our input is already a C-style string (`const char*`) or we have a `string_view`.

We don't necessarily want to create a new `std::string` just to search the map.

Why?

Because creating a temporary string can involve copying characters and sometimes allocating memory.

We want to search using the existing characters directly.

This is where **heterogeneous lookup** comes in.

# **2. Complete program**

Let's first see the complete working program. Don't worry if some lines look unfamiliar. We'll break down every line afterward.

```

#include <iostream>
#include <string>
#include <string_view>
#include <unordered_map>
#include <array>
#include <cstdint>
#include <functional>

using namespace std;

// Each bitmap contains 2 words.
// Each uint64_t can store 64 bits.
// So total capacity = 2 * 64 = 128 bits.
constexpr size_t LIVE_EVENT_HC_BITMAP_WORDS = 2;

using BitmapWords = array<uint64_t, LIVE_EVENT_HC_BITMAP_WORDS>;


// Custom hash function for string and string_view lookups.
struct StringHash {

    // Tells unordered_map that this hash function
    // supports different but compatible key types.
    using is_transparent = void;

    // Accept string_view instead of requiring std::string.
    size_t operator()(string_view sv) const noexcept {

        // Calculate hash using the characters in sv.
        return hash<string_view>{}(sv);
    }
};


// Our main data structure.
struct live_event_bitmap_index {

    // Maps metadata ID to bitmap slot.
    unordered_map<int, uint16_t> meta_id_to_slot;

    // Maps string values to their corresponding bitmaps.
    // StringHash = our custom hash function.
    // equal_to<> = transparent equality comparison.
    unordered_map<string, BitmapWords, StringHash, equal_to<>> value_to_bitmap;

    uint16_t next_slot = 0;
};


// Function to search for a value in our bitmap index.
void find_bitmap(
    const live_event_bitmap_index& index,
    string_view normalized_value
) {

    // Check whether the search value is empty.
    if (normalized_value.empty()) {
        cout << "Empty value. Nothing to search.\n";
        return;
    }

    // Search using string_view.
    // No temporary std::string is needed.
    const auto it = index.value_to_bitmap.find(normalized_value);

    // Check whether the value exists.
    if (it == index.value_to_bitmap.end()) {
        cout << normalized_value << " not found\n";
        return;
    }

    cout << normalized_value << " found!\n";

    // Access the bitmap associated with this value.
    const BitmapWords& bitmap = it->second;

    cout << "Bitmap words:\n";

    for (size_t i = 0; i < bitmap.size(); i++) {
        cout << "Word " << i << " = " << bitmap[i] << '\n';
    }
}


int main() {

    live_event_bitmap_index index;

    // Create two example bitmaps.
    BitmapWords cricket_bitmap = {10, 20};
    BitmapWords football_bitmap = {30, 40};

    // Insert values into the map.
    index.value_to_bitmap["cricket"] = cricket_bitmap;
    index.value_to_bitmap["football"] = football_bitmap;

    // Insert metadata IDs and slots.
    index.meta_id_to_slot[101] = 0;
    index.meta_id_to_slot[102] = 1;

    index.next_slot = 2;

    // Search using std::string_view.
    string_view search_value = "cricket";

    find_bitmap(index, search_value);

    cout << "\n";

    // Search for a value that does not exist.
    find_bitmap(index, "hockey");

    cout << "\n";

    // Search using a std::string as well.
    string normal_string = "football";

    find_bitmap(index, normal_string);

    return 0;
}

```

**Compile and run:**

```
g++ -std=c++20 main.cpp -o main
./main
```

We use C++20 because heterogeneous lookup for `std::unordered_map` was introduced in C++20.

Expected output

```
cricket found!
Bitmap words:
Word 0 = 10
Word 1 = 20

hockey not found

football found!
Bitmap words:
Word 0 = 30
Word 1 = 40
```

# **3. Understand every important concept**

## **A. What is&#x20;**`BitmapWords`**?**

Your original code:

```
using BitmapWords = std::array<uint64_t, LIVE_EVENT_HC_BITMAP_WORDS>;
```

Let's break it down.

First:

```
uint64_t
```

Means an unsigned integer of 64 bits (8 bytes).

It can store:

- 0 to 18,446,744,073,709,551,615.
- Or, if we think in binary, 64 individual bits.

Now:

```
array<uint64_t, 2>
```

Means an array containing two `uint64_t` values.

For example:

```
BitmapWords bitmap = {10, 20};
```

Memory conceptually:

**BitmapWords**

**Word 0**

# **10**

64 bits

**Word 1**

# **20**

64 bits

Total capacity: 128 bits

Why use a bitmap?

Suppose we have 128 slots. We can represent whether each slot is present or absent using 128 bits instead of storing 128 separate Boolean values.

## **B. What is&#x20;**`unordered_map`**?**

Your code:

```
unordered_map<string, BitmapWords> value_to_bitmap;
```

Think of it as a dictionary.

| Key          | Value      |
| ------------ | ---------- |
| `"cricket"`  | `{10, 20}` |
| `"football"` | `{30, 40}` |
| `"hockey"`   | `{50, 60}` |

The key is a string, and the value is a bitmap.

For example:

```
value_to_bitmap["cricket"] = {10, 20};
```

Means:

> Store the bitmap `{10, 20}` against the key `"cricket"`.

How does `unordered_map` find a key?

It uses two important operations:

1. Hash function: calculates a hash from the key.
2. Equality function: checks whether keys are equal when needed.

This brings us to your custom hash.

## **C. What is&#x20;**`StringHash`**?**

Your code:

```
struct StringHash {

    using is_transparent = void;

    size_t operator()(string_view sv) const noexcept {
        return hash<string_view>{}(sv);
    }
};
```

Let's understand each line.

**1.&#x20;**`struct StringHash`

We are creating our own custom hash-function object.

Why?

Because we want to control how `unordered_map` calculates hashes.

**2.&#x20;**`operator()`

```
size_t operator()(string_view sv) const noexcept
```

This is called an overloaded function-call operator.

It allows us to use an object like a function.

For example:

```
StringHash hasher;

size_t result = hasher("cricket");
```

This internally calls:

```
hasher.operator()("cricket");
```

The parameter is `string_view`, so the text can be viewed without creating an owning string.

**3. What is&#x20;**`std::hash<std::string_view>{}(sv)`**?**

This is the most important line:

```
return hash<string_view>{}(sv);
```

Break it down:

```
hash<string_view>
```

This is the standard library's hash-function type specialized for `string_view`.

```
hash<string_view>{}
```

Creates a temporary object of that hash-function type.

```
hash<string_view>{}(sv)
```

Calls that object's `operator()` with `sv`.

In simple words:

> Calculate and return the hash value of the characters in `sv`.

The output is a `size_t`, which is an unsigned integer type used for sizes and hash values.

**4. What does&#x20;**`const`**&#x20;mean here?**

```
size_t operator()(string_view sv) const
```

The `const` after the brackets means this function will not modify the `StringHash` object.

**5. What does&#x20;**`noexcept`**&#x20;mean?**

```
const noexcept
```

It declares that this function does not throw exceptions.

## **D. What is&#x20;**`std::string_view`**?**

This is very important for your interview.

Consider:

```
string str = "cricket";
```

A `std::string` owns its characters.

It manages its own memory and stores the text.

Now:

```
string_view sv = str;
```

A `string_view` does NOT create another copy of `"cricket"`.

It simply looks at the existing characters.

Think of it like this:

**Memory concept**

**std::string str**\
`"cricket"`

Owns the character data

string_view refers to the same data

**std::string_view sv**

Views "cricket"

Does not own or copy the characters

For example:

```
string str = "cricket";

string_view sv = str;

cout << sv;
```

Output:

```
cricket
```

Both refer to the same character data.

A `string_view` generally stores:

- A pointer to the character data.
- The length of the data.

**Important:** Since `string_view` doesn't own the characters, the original data must remain alive while you use the view.

For example, this is dangerous:

```
string_view get_name() {
    string str = "cricket";
    return str;  // Dangling view!
}
```

After the function returns, `str` is destroyed. The returned view refers to invalid memory.

## **E. What is&#x20;**`is_transparent = void`**?**

This is the most important part of your original code.

```
struct StringHash {
    using is_transparent = void;

    size_t operator()(string_view sv) const noexcept {
        return hash<string_view>{}(sv);
    }
};
```

First, understand the problem.

Suppose your map is:

```
unordered_map<string, int> mp;
```

And you have:

```
string_view search = "cricket";
```

Now you try:

```
mp.find(search);
```

In C++17, this does not work for `unordered_map`.

Why?

Because the map's key type is `string`, but you're passing `string_view`.

Before C++20, you generally needed to convert it:

```
mp.find(string(search));
```

This creates a temporary `std::string`.

We want to avoid that.

**Solution: Transparent lookup**

C++20 allows heterogeneous lookup in `unordered_map`.

To enable it, two things are needed:

1. A transparent hash function.
2. A transparent equality comparator.

For the hash function, we write:

```
using is_transparent = void;
```

This is a special marker type.

It tells the compiler/library:

> My hash function supports lookup using types other than the map's actual key type.

For example, the map's key is `std::string`, but our hash function accepts `std::string_view`.

This allows:

```
mp.find(string_view("cricket"));
```

without creating a temporary string.

Notice that `is_transparent` itself does not calculate a hash. It is just a marker that enables the heterogeneous lookup overload.

## **F. What is&#x20;**`std::equal_to<>`**?**

Your declaration:

```
unordered_map<string, BitmapWords, StringHash, equal_to<>>
    value_to_bitmap;
```

Let's understand its four template parameters.

```
unordered_map<
    Key,
    Value,
    Hash,
    KeyEqual
>
```

| Parameter | Your code     | Meaning          |
| --------- | ------------- | ---------------- |
| Key       | `string`      | Map key          |
| Value     | `BitmapWords` | Map value        |
| Hash      | `StringHash`  | Hash calculation |
| KeyEqual  | `equal_to<>`  | Key comparison   |

Now, this:

```
equal_to<>
```

is the transparent version of the standard equality comparator.

It essentially compares two values using:

```
a == b
```

Why do we need it?

Because we want to compare:

```
string
```

with:

```
string_view
```

For example:

```
string str = "cricket";
string_view sv = "cricket";

cout << (str == sv);
```

Output:

```
1
```

The strings contain the same characters.

`std::equal_to<>` can perform this comparison without requiring both operands to have exactly the same type.

Compare these two declarations:

```
equal_to<string>
```

This uses `string` as the comparator's fixed type.

```
equal_to<>
```

This is a transparent, generic comparator. It can accept different compatible types.

**Remember:** Both the hash and equality operations must support the lookup type. Otherwise, heterogeneous lookup cannot work.

## **G. Why do we use this particular map declaration?**

Let's compare your two original declarations.

**Old declaration:**

```
unordered_map<string, BitmapWords> value_to_bitmap;
```

This uses:

- Default hash function for `string`.
- Default equality comparator.

Lookup:

```
string_view sv = "cricket";

auto it = value_to_bitmap.find(string(sv));
```

We explicitly create a string.

**New declaration:**

```
unordered_map<
    string,
    BitmapWords,
    StringHash,
    equal_to<>
> value_to_bitmap;
```

Now we can write:

```
string_view sv = "cricket";

auto it = value_to_bitmap.find(sv);
```

No temporary `std::string` is required.

**Old approach**

`string_view`

`string(sv)` creates a temporary string

`find(string)`

**New approach**

`string_view`

`find(string_view)`

No temporary string needed

One clarification: the old declaration can also use heterogeneous lookup in C++20 if you explicitly supply transparent hash and equality objects. It is the combination of the new declaration's custom hash and transparent comparator that enables it here.

# **4. Understand&#x20;**`find()`**&#x20;internally**

Now let's understand these two lines from your actual code.

```
const auto it = index->value_to_bitmap.find(normalized_value);

if (it == index->value_to_bitmap.end()) {
    return;
}
```

Suppose the map contains:

```
value_to_bitmap["cricket"] = {10, 20};
value_to_bitmap["football"] = {30, 40};
```

And:

```
string_view normalized_value = "cricket";
```

When you execute:

```
auto it = value_to_bitmap.find(normalized_value);
```

Conceptually, the following happens:

1. **Receive the search key**

   `normalized_value = "cricket"` (string_view)
2. **Calculate its hash**

   `StringHash::operator()(normalized_value)` is called.
3. **Find the appropriate bucket**

   `unordered_map` uses the hash to locate the bucket.
4. **Compare the key**

   If necessary, `equal_to<>` compares the stored key with the search key.
5. **Return an iterator**

   If found, return an iterator pointing to the matching key-value pair. Otherwise, return `end()`.

Now:

```
if (it == value_to_bitmap.end())
```

Means:

> Did the search fail?

If yes, return.

If no, access the value:

```
it->second
```

Remember:

- `it->first` = key (`"cricket"`)
- `it->second` = value (`BitmapWords`)

For example:

```
cout << it->first;
cout << it->second[0];
```

Output:

```
cricket
10
```

# **5. Understand your original code's other lines**

**1. Why&#x20;**`'\0' == normalized_value[0]`**?**

Your original code:

```
if ('\0' == normalized_value[0]) {
    return;
}
```

This checks whether the first character is the null terminator.

For an empty, null-terminated C string, the first character is `'\0'`.

However, if `normalized_value` is a `std::string_view`, prefer:

```
if (normalized_value.empty()) {
    return;
}
```

This is safer and clearer because a `string_view` can represent a substring that isn't null-terminated.

**2. Why&#x20;**`const auto it`**?**

```
const auto it = index->value_to_bitmap.find(normalized_value);
```

- `auto` means compiler automatically determines the iterator type.
- `const` means the iterator variable itself cannot be reassigned.

You could simply write:

```
auto it = index->value_to_bitmap.find(normalized_value);
```

Both work for this lookup.

**3. Why do we have&#x20;**`uint16_t next_slot`**?**

```
uint16_t next_slot;
```

This stores the next available bitmap slot number.

`uint16_t` is an unsigned 16-bit integer, so its range is 0 to 65,535.

For example:

```
index.next_slot = 0;

// Allocate slots
index.next_slot++;  // 1
index.next_slot++;  // 2
```

**4. Why do we have two maps?**

```
unordered_map<int, uint16_t> meta_id_to_slot;
```

Maps metadata IDs to bitmap slot numbers.

Example:

| Metadata ID | Slot |
| ----------- | ---- |
| 101         | 0    |
| 102         | 1    |
| 103         | 2    |

And:

```
unordered_map<string, BitmapWords, StringHash, equal_to<>>
    value_to_bitmap;
```

Maps actual string values to their bitmaps.

These are two different lookup operations serving different purposes.

# **6. Important correction in your original code**

You shared:

```
unordered_map<string, BitmapWords> value_to_bitmap;

unordered_map<string, BitmapWords, StringHash, equal_to<>> value_to_bitmap;
```

You cannot declare both members with the same name in the same struct.

You should use only the second declaration if you want transparent lookup using `string_view`.

Correct:

```
struct live_event_bitmap_index {

    unordered_map<int, uint16_t> meta_id_to_slot;

    unordered_map<string, BitmapWords, StringHash, equal_to<>> value_to_bitmap;

    uint16_t next_slot;
};
```

# **7. Final interview revision**

| Concept          | Simple meaning                                                     |
| ---------------- | ------------------------------------------------------------------ |
| `unordered_map`  | Key-value storage using hashing                                    |
| `std::hash`      | Calculates a hash value                                            |
| `StringHash`     | Our custom hash function                                           |
| `operator()`     | Allows an object to be called like a function                      |
| `string`         | Owns and manages character memory                                  |
| `string_view`    | Views existing characters without owning them                      |
| `is_transparent` | Enables heterogeneous lookup when supported by the comparator/hash |
| `equal_to<>`     | Generic equality comparison                                        |
| `find()`         | Searches for a key and returns an iterator                         |
| `end()`          | Iterator representing not found / past the end                     |
| `it->first`      | Key                                                                |
| `it->second`     | Value                                                              |
| `noexcept`       | Function promises not to throw                                     |

## **5 questions to test yourself**

**1. What is the main advantage of string_view?**

It copies strings faster

It views existing characters without owning/copying them

It stores strings in the vtable



**2. What does using is_transparent = void tell the unordered_map?**

Use a different memory allocator

The hash supports compatible lookup types

Disable hashing



**3. What does equal_to<> mean?**

Compare only integers

Generic equality comparison

Calculate the hash



**4. Who calls StringHash::operator() during find()?**

We must call it manually

unordered_map internally

The operating system



**5. Which C++ standard introduced heterogeneous lookup for unordered_map?**

C++11

C++17

C++20



Check my answers

**My recommendation:** Make sure you understand sections D, E, F and G particularly well. They explain the actual optimization in your PubMatic code: searching an `unordered_map` using `string_view` without constructing a temporary `std::string`.