// vt.cpp
#include <cstdint>
#include <cstdio>
#include <cstring>

struct A {
    // virtual 
    void f() { std::puts("A::f"); }
    // virtual -> not allowed -> not possible
    A() {
        std::puts("C-A");
    }
    virtual 
    ~A() { std::puts("D-A"); }
    int a = 1;
};
struct B : A {
    void f()  { std::puts("B::f"); }
    B(){
           std::puts("C-B");
    }
    ~B() { std::puts("D-B"); }
    int b = 2;
};

struct M1 {
    virtual void m1() {}
    int x = 0;
};
struct M2 {
    virtual void m2() {}
    int y = 0;
};
struct MI : M1, M2 {
    void m1() override {}
    void m2() override {}
    int z = 0;
};

struct NoV {
    int a;
};
struct WithV {
    virtual void f() {}
    int a;
};
struct Base {
    int p = 7;
    void show() const { std::printf("Base p=%d\n", p); }
};
struct Der : Base {
    int q = 9;
};

int main() {
    // std::printf("sizeof NoV=%zu WithV=%zu A=%zu B=%zu M1=%zu M2=%zu MI=%zu\n",
    //             sizeof(NoV), sizeof(WithV), sizeof(A), sizeof(B), sizeof(M1),
    //             sizeof(M2), sizeof(MI));

    A* a = new B;
    a->f(); // dynamic dispatch -> B::f
    delete a;
    // B b;
    // A a = b;
    

    // // peek at vptr (implementation-specific, for understanding only)
    // void** vptr = *reinterpret_cast<void***>(pa);
    // std::printf("vptr slot0=%p slot1=%p (f, then dtor entries)\n", vptr[0],
    //             vptr[1]);

    // // slicing: copy a B into an A -> vptr is reset to A's, derived data lost
    // A sliced = b;
    // sliced.f(); // prints A::f
    // std::printf("sliced sizeof=%zu\n", sizeof(sliced));

    // // MI: casting to the 2nd base adjusts the pointer
    // MI mi;
    // M2* p2 = &mi;
    // std::printf("&mi=%p  (M2*)=%p  delta=%td\n", (void*)&mi, (void*)p2,
    //             (char*)p2 - (char*)&mi);

    // // virtual dtor: delete through base pointer runs ~B then ~A
    // A* heap = new B;
    // delete heap;
    return 0;
}



/*

#include <iostream>
using namespace std;

class A {
    int x;
};

class B {
    int x;
public:
    virtual void show() {}
};

int main() {
    cout << "Size of class A: " << sizeof(A) << endl;
    cout << "Size of class B: " << sizeof(B) << endl;

    return 0;
}

Size of class A: 4
Size of class B: 16

When inheritance is declared as virtual, the derived classes share a single common base class instance, so ambiguity is removed.


*/