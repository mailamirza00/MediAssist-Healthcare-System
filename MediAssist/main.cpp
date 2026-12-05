#include <iostream>
#include <string>
#include "Hospital.h"
#include "Server.h"
using namespace std;

int main() {
    Hospital hospital;
    int choice = 0;

    cout << "========== MEDIASSIST ==========" << endl;
    cout << "1. Web Dashboard (http://localhost:8080)" << endl;
    cout << "2. Console Menu" << endl;
    cout << "3. Automated Console Demo" << endl;
    cout << "Enter your choice: ";
    cin >> choice;
    cin.ignore(10000, '\n');

    if (choice == 2) {
        hospital.runConsole();
    }
    else if (choice == 3) {
        hospital.runDemo();
    }
    else {
        Server server(8080, hospital);
        return server.run();
    }
    return 0;
}