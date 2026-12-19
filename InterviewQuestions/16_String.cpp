#include <string>
#include <iostream>
using namespace std;

class String{

    public:
    String() : res(nullptr), len(0){ // initializer 
        /*
        const int a;
        int & men;
        these members has to be initialized in initializer
        */
    }
    String (const char* ch) {
        len = strlen(ch);
        res = new char[len+1];
        strcpy(res, ch);
    }
    String (const String& str){
       this->res = new char[str.len + 1];
       strcpy(this->res, str.res);
    }
    
    String& operator=(String& str){
        if(this != &str) {
            delete [] res;
            len = str.len;
            res = new char[len+1];
            strcpy(res, str.res);
        }
        return *this;
    }
    int length(){
        return len;
    }
    friend ostream& operator<<(ostream& out, String &s);
    friend istream& operator>>(istream& out, String &s);
    private:
    char* res;
    int len;

};

// 

ostream& operator<<(ostream&out, String& str){
    out << str.res;
    return out;
}
istream& operator>>(istream&in, String& str){
    in >> str.res;
    return in;
}
int main(){
    String str1; // default constructor
    String str2 = "hello";  // parameterised constructor
    String str3 = str1; // copy constructor
    str3 = str2; // <- copy assignment operator and str3 = "hello" <- copy assignment operator
    int len = str2.length(); 
    cout << str2; // overloading << 
    /* 
    We have two ways to overload
    1. just like we have implemeted  copy assignment operator
    we do same in ostream class,
    but we are not allowed

    2. we create function with operator overloading 
    ans pass cout and String object to this ooverloading function

    */
    cin >> str1; // overloading >>
    String str5(str1);
}