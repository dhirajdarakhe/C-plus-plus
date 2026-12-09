#include <iostream>
using namespace std;

class Meters {
public:
    Meters(int v) : value(v) {}
    int value;
};

void printDistance(Meters m) {
    cout << m.value << " meters" << endl;
}

int main() {
    printDistance(5);          // ERROR because of explicit
    // printDistance(Meters(5));     // OK: you clearly say "5 is meters"
    Meters m(5);
    Meters m2 = 3; // ERROR because of explicit
    printDistance(m);
    printDistance(m2);
}