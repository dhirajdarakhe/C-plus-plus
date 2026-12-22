#include <iostream>
using namespace std;

int main() {
    int a, b;
    cout << "Enter two numbers: ";
    cin >> a >> b;

    try {
        if (b == 0) {
            throw "Division by zero is not allowed";
        }
        cout << "Result = " << a / b << endl;
    }
    catch (const char* msg) {
        cout << "Exception: " << msg << endl;
    }

    return 0;
}

#include <iostream>
using namespace std;

int main() {
    try {
        throw 100;
    }
    catch (int x) {
        cout << "Caught exception: " << x << endl;
    }

    return 0;
}


#include <iostream>
using namespace std;

class MyException {
public:
    const char* what() const {
        return "Custom exception: division by zero";
    }
};

int main() {
    int a = 10, b = 0;

    try {
        if (b == 0) {
            throw MyException();
        }
        cout << a / b << endl;
    }
    catch (MyException& e) {
        cout << e.what() << endl;
    }

    return 0;
}


#include <iostream>
using namespace std;

class MyException{
    string ex;
    public:
    MyException(string ex_){
        ex = ex_;
    }
    string what(){
        return ex;
    }
};

int main(){
    try{
         int b = 0;
    if(b == 0){
        throw  MyException("b is zero");
    }
    }
    catch(MyException ex){
        cout << ex.what();
    }
}