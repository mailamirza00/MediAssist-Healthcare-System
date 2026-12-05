#pragma once
#include <iostream>
#include <string>
using namespace std;

struct DoctorNode {
    int id;
    string name;
    string specialty;
    int department;
    bool available;
    int load;              // number of active patients
    DoctorNode* next;

    DoctorNode(int doctorId, string doctorName, string doctorSpecialty, int dept) {
        id = doctorId;
        name = doctorName;
        specialty = doctorSpecialty;
        department = dept;
        available = true;
        load = 0;
        next = NULL;
    }
};

class DoctorList {
private:
    DoctorNode* head;
    int nextId;

public:
    DoctorList() {
        head = NULL;
        nextId = 101;
    }

    ~DoctorList() {
        while (head != NULL) {
            DoctorNode* nextnode = head->next;
            delete head;
            head = nextnode;
        }
    }

    DoctorNode* first() {
        return head;
    }

    DoctorNode* find(int doctorId) {
        DoctorNode* temp = head;
        while (temp != NULL) {
            if (temp->id == doctorId) {
                return temp;
            }
            temp = temp->next;
        }
        return NULL;
    }

    int add(string name, string specialty, int department) {
        DoctorNode* newnode = new DoctorNode(nextId, name, specialty, department);
        nextId++;

        if (head == NULL) {
            head = newnode;
        }
        else {
            DoctorNode* temp = head;
            while (temp->next != NULL) {
                temp = temp->next;
            }
            temp->next = newnode;
        }
        return newnode->id;
    }

    // Least-loaded available doctor in a department
    DoctorNode* bestFor(int department) {
        DoctorNode* best = NULL;
        DoctorNode* temp = head;
        while (temp != NULL) {
            if (temp->department == department && temp->available) {
                if (best == NULL || temp->load < best->load) {
                    best = temp;
                }
            }
            temp = temp->next;
        }
        return best;
    }
};
