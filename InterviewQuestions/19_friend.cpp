#include <iostream>
using namespace std;

class BankAccount {
private:
    string accountHolder;
    double balance;

public:
    BankAccount(string name, double bal) {
        accountHolder = name;
        balance = bal;
    }

    // Friend function declaration
    friend void showAccountDetails(BankAccount acc);

    // Friend class declaration
    friend class BankManager;
};

// Friend function definition
void showAccountDetails(BankAccount acc) {
    cout << "Friend Function Access:" << endl;
    cout << "Account Holder: " << acc.accountHolder << endl;
    cout << "Balance: " << acc.balance << endl;
}

// Friend class definition
class BankManager {
public:
    void updateBalance(BankAccount &acc, double amount) {
        acc.balance += amount;
        cout << "\nFriend Class Access:" << endl;
        cout << "Updated Balance for " << acc.accountHolder << ": " << acc.balance << endl;
    }
};

int main() {
    BankAccount acc1("Alice", 5000);

    // Access using friend function
    showAccountDetails(acc1);

    // Access using friend class
    BankManager manager;
    manager.updateBalance(acc1, 1500);

    return 0;
}