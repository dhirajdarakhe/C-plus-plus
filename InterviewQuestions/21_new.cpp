#include <iostream>
using namespace std;

class Test {
public:
    Test() { cout << "Constructor called" << endl; }
    ~Test() { cout << "Destructor called" << endl; }
};

int main() {
    Test* t1 = new Test();
    delete t1;

    Test* t2 = (Test*)malloc(sizeof(Test));
    free(t2);

    return 0;
}

/*

Difference between new/delete and malloc/free

1. Language
   - new/delete : Used in C++
   - malloc/free: Used in C

2. Memory allocation
   - new allocates memory and calls constructor
   - malloc only allocates memory

3. Memory deallocation
   - delete frees memory and calls destructor
   - free only deallocates memory

4. Type safety
   - new/delete is type-safe
   - malloc returns void*

5. Type casting
   - new does not need type casting
   - malloc usually needs type casting in C++

6. Overloading
   - new/delete can be overloaded
   - malloc/free cannot be overloaded

*/
