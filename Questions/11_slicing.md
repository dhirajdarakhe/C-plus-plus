Let's understand Object Slicing in C++ with a very simple example.
1. What is object slicing?
Imagine we have a parent class A and a child class B.
class A {
public:
    int x = 10;

    virtual void f() {
        cout << "A::f()" << endl;
    }
};

class B : public A {
public:
    int y = 20;

    void f() override {
        cout << "B::f()" << endl;
    }
};


Here:
- A has one variable: x.
- B inherits x from A and has its own variable y.
- B overrides the function f().
Think of a B object like this:
Object b (type B)
A part (Parent)
x = 10

B part (Child)
y = 20

Conceptually, B contains both the A and B parts.

2. What happens when we copy B into A?
Consider:
B b;

A sliced = b;


Here is the important part:
- b is a complete B object.
- sliced is an A object.
- We are copying a B object into an A object by value.
C++ copies only the A portion.
Before copying
B object (b)
x = 10
y = 20


COPY INTO A BY VALUE

After copying
A object (sliced)
x = 10

B's extra variable y is lost.


This is called Object Slicing.

The child-specific portion gets sliced off when copying into the parent object.
3. Let's verify with code
#include <iostream>
using namespace std;

class A {
public:
    int x = 10;

    virtual void f() {
        cout << "A::f()" << endl;
    }
};

class B : public A {
public:
    int y = 20;

    void f() override {
        cout << "B::f()" << endl;
    }
};

int main() {
    B b;

    A sliced = b;  // Object slicing!

    cout << sliced.x << endl;
    sliced.f();

    cout << b.x << endl;
    cout << b.y << endl;
    b.f();
}


Output:
10
A::f()
10
20
B::f()


Why?
Statement	Explanation
sliced.x	10, copied from A part
sliced.f()	Calls A::f()
b.x	10
b.y	20, still exists in original B
b.f()	Calls B::f()

4. How to avoid object slicing?
Instead of copying by value, use a pointer or reference.

Using a pointer:
B b;

A* ptr = &b;

ptr->f();


Output:
B::f()


Using a reference:
B b;

A& ref = b;

ref.f();


Output:
B::f()


Why does this work?

Because ptr and ref refer to the original B object. They don't create a new A object.

Therefore, the original object's dynamic type is still B, and virtual dispatch calls B::f().

5. Remember this for your interview
Code	Slicing?	Function called
A obj = b;	Yes	A::f()
A* ptr = &b;	No	B::f()
A& ref = b;	No	B::f()

One-line interview answer:

Object slicing occurs when a derived-class object is copied into a base-class object by value. Only the base-class portion gets copied, so derived-class members and polymorphic behavior are lost.
Important to remember
By value = slicing possible.

By pointer/reference = no slicing.

One small clarification: pointers and references don't prevent every possible loss of polymorphism, but they avoid slicing in this example because they don't create a new base-class object.