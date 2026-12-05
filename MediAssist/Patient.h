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
    int departmentId;
    int doctorId;
    int priority;          // 1 = critical ... 4 = routine
    string status;
    string triageReason;
    int registeredAt;      // treatment count when the patient registered
    bool aged;             // true once the priority has been raised by aging

    Patient() {
        id = 0;
        age = 0;
        departmentId = -1;
        doctorId = -1;
        priority = 4;
        status = "Registered";
        triageReason = "";
        symptoms = "";
        registeredAt = 0;
        aged = false;
    }

    Patient(int i, string n, int a) {
        id = i;
        name = n;
        age = a;
        departmentId = -1;
        doctorId = -1;
        priority = 4;
        status = "Registered";
        triageReason = "";
        symptoms = "";
        registeredAt = 0;
        aged = false;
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
        cout << "Department ID: " << departmentId << endl;
        cout << "Doctor ID: " << doctorId << endl;
        cout << "Priority: P" << priority << endl;
        cout << "Status: " << status << endl;
        cout << "Triage notes: " << triageReason << endl;
    }
};