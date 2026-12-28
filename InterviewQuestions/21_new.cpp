#include <iostream>
using namespace std;

class Test {
public:
    Test() { cout << "Constructor called" << endl; }
    ~Test() { cout << "Destructor called" << endl; }
};

int main1() {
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










/******************************************************************************

                              Online C++ Compiler.
               Code, Compile, Run and Debug C++ program online.
Write your code in this editor and press "Run" button to compile and execute it.

*******************************************************************************/

// #include <bits/stdc++.h>
using namespace std;

struct xx{
	char *x;
};

// #include "iostream"
// using namespace std;

void memoryAddress(const int& x, const char& y)
{
 cout << "The memory address of 1st variable " << &y << endl;
//  cout << "The memory address of 2st variable " <<static_cast<const void*>(&y) << endl;
}

int m1ain()
{
//  int *i = {10, 12};
//  char k = 'H';
//   cout << "The memory address of 1st variable " << &k << endl;
//  memoryAddress(i, k);
 return 0;
}
void main21() {
    // char *x = "123";
    // *(x+1) = 'x';
    // printf("%s", x);
    // char arr[10]; 
    // char *p = arr; 
    // cout << sizeof(arr) << " " <<  sizeof(p);
   //  int (*p)[10] = malloc(1000);
   //  int (*p)[10] = (int (*)[10])malloc(1000);
   //  cout << sizeof(*p) << endl;;
   //  int *k;
   //  cout<<sizeof(k) << endl;
   //  cout << p[2][5]<< endl;;
   //  cout <<p[2000][9]<< endl;;
   // struct s { int len; char *data; };
   // struct s { 
   //    char a; 
   //    void *p; 
   //    char b; 
   // };
   // struct s { int data[1]; long long len; };
   // // cout << sizeof(struct s)<< endl;
   // s *s1 = (s*) malloc(1000);
   // // cout<<sizeof(s1) << endl;
   // for(int i = 0; i < 50; ++i){
   //    s1->data[i] = i;
   // }
   // s1->len = 100;
   // for(int i = 0; i < 50; ++i){
   //    cout << s1->data[i]<<" ,";
   // }
   //  cout << s1->len<<" ,";
   

    /*
    - "123" is a string literal.
    - It is stored in memory that must not be modified.
    - x is just a pointer holding its address.
    Stack
    x → address of string literal
    Read-only data section (.rodata, typically)
    */
}

// [..................................]
// [..................................]
// int main()
// {
//     xx *x1 = (xx*)malloc(100);
//     // x1->x = (char*)malloc(100);
//     x1->x[10000] = 'a';
//     // // cout<< x1->x[10000];
//     // std::cout<< x1->x[10000]<<std::endl;
//     // xx ele;
//     std::cout<< sizeof(x1->x)  <<std::endl;
//     // ele.x[10] = 'c';
//     // std::cout<< ele.x[10]<<std::endl;
//     return 0;
// }


// #include <iostream>
// using namespace std;


int main() {
   //  const int a = 10;  // Originally NOT const

   //  int* q = const_cast<int*>(&a);

   //  *q = 20;  // Safe!

   //  cout << a<< " "<< *q<< endl;
   vector<int> v;
   for(int i =0 ; i < 100; ++i){
      cout<<v.capacity()<<endl;
      v.push_back(i);
   }

    return 0;
}