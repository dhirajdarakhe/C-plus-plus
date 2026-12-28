// ----  1 --------

#include <iostream>
using namespace std;


class Student {
    int age = 20;

public:
    void fun(int a) {
        age = a;  // Allowed: can modify object members
        cout << "Non-const fun: " << age << endl;
    }

    void fun(int &a) const {
        a++; // we can modify this
        //  age = a; ERROR: cannot modify object members
        cout << "Const fun: " << age << endl;
    }
};

/*
A const member function cannot modify the object's 
normal member variables, 
but it can modify variables passed by non-const reference.
*/
int main() {
    Student s;
    s.fun(25);  // Calls non-const version

    const Student s2;
    s2.fun(30); // Calls const version

    return 0;
}


// ------ 2 -------

/*
Q: Why use const_cast?
Ans: The main goal of const_cast is to remove the constness of some pointer and variable, 
so that we can change the value of the underlying variable that is pointed by const pointer/reference.

Syntax for const_cast:
const_cast(T)(var)

T: it will always be a pointer or reference
var: var will always be a pointer or reference

Failure case:
If the underlying value is itself const and 
it is pointed by some const ref/pointer. If we try to remove the constness of this 
pointer/reference and then change the value of underlying variable. We will get the undefined behaviour. 
Because we can remove the constness from pointer/reference but not from the underlying value itself 
(In this case underlying value itself is const)

*/
#include <iostream>
using namespace std;

int main() {
    int a = 10;  // Originally NOT const

    const int* p = &a;

    int* q = const_cast<int*>(p);

    *q = 20;  // Safe!

    cout << *p << endl;
    /*
    const int a = 10;  // Originally NOT const

    int* q = const_cast<int*>(&a);

    *q = 20;  // Safe!

    cout << a<< " "<< *q<< endl;

    return 0;
    it doesn't change original object
    */

    return 0;
}
// ->  20



// ------------------------------------------ 4 ------------------------------------------
// "Why is C++ preferred over Java in HFT systems?", you can say:

// "One major reason is predictable latency. 
// Java uses automatic garbage collection, 
// which can introduce pauses or additional CPU and memory pressure. 
// In HFT, even microsecond-level delays can matter. 
// C++ gives us greater control over memory allocation and object lifetimes through RAII, 
// custom allocators, object pools and preallocation. This helps reduce allocation overhead and 
// improve tail latency. C++ doesn't guarantee predictable latency automatically, 
// but it gives engineers more control over achieving it.

// ------------------------------------------ 4 ------------------------------------------
// ------------------------------------------ 4 ------------------------------------------
// ------------------------------------------ 4 ------------------------------------------
// ------------------------------------------ 4 ------------------------------------------
// ------------------------------------------ 4 ------------------------------------------
// ------------------------------------------ 4 ------------------------------------------
// ------------------------------------------ 4 ------------------------------------------
// ------------------------------------------ 4 ------------------------------------------
// ------------------------------------------ 4 ------------------------------------------
// ------------------------------------------ 4 ------------------------------------------
// ------------------------------------------ 4 ------------------------------------------