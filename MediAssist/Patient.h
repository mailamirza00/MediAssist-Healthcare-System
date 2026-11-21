#pragma once
#include <iostream>
#include <string>
using namespace std;

class Patient {
public:
    int id;
    string name;
    int age;
    string symptoms;
    string department;
    int priority;
    string status;

    Patient() {
        id = 0;
        age = 0;
        priority = 4;
        symptoms = "";
        department = "";
        status = "Registered";
    }

    Patient(int i, string n, int a) {
        id = i;
        name = n;
        age = a;
        symptoms = "";
        department = "";
        priority = 4;
        status = "Registered";
    }

    void setDetails(string s, string d, int p) {
        symptoms = s;
        department = d;
        priority = p;
    }

    void updateStatus(string s) {
        status = s;
    }

    void display() {
        cout << "\n----- PATIENT DETAILS -----" << endl;
        cout << "Patient ID: " << id << endl;
        cout << "Name: " << name << endl;
        cout << "Age: " << age << endl;
        cout << "Symptoms: " << symptoms << endl;
        cout << "Department: " << department << endl;
        cout << "Priority: " << priority << endl;
        cout << "Status: " << status << endl;
    }
};

