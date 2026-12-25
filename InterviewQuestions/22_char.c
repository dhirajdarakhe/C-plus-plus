#include <stdio.h>
#include <string.h>


int main1() {
    char x[] = "123";
    x[1] = 'x';
    printf("%s", x);
    /*
    C creates a character array and copies the string literal into that array.
    and keep this into Stack memory (array x)
    there are two copies of the string contents involved.
    */
}

int main1() {
    char *x = "123";
    x[1] = 'x';
    printf("%s", x);
    /*
    - "123" is a string literal.
    - It is stored in memory that must not be modified.
    - x is just a pointer holding its address.
    Stack
    x → address of string literal
    Read-only data section (.rodata, typically)
    */
}

// 3. Where exactly is the string literal?
// On a typical compiled Linux/macOS executable:
// Memory                     Purpose
// section	
// .text	         Machine instructions
// .rodata	         Read-only constants and string literals (typically)
// .data	         Initialized global/static variables
// .bss	             Uninitialized global/static variables
// Stack	         Local variables
// Heap	              Dynamically allocated memory
























