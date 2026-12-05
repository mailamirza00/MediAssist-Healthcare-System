#pragma once
#include <iostream>
#include <string>
#include "Util.h"
using namespace std;

struct NameNode {
    string name;
    int patientId;
    NameNode* next;

    NameNode(string n, int id) {
        name = n;
        patientId = id;
        next = NULL;
    }
};

// Hash table keyed by patient name.
// The hash is the sum of the letter codes, modulo SIZE. Collisions use chaining.
class NameIndex {
private:
    static const int SIZE = 13;
    NameNode* table[SIZE];

    int hashName(string name) {
        int sum = 0;
        for (int index = 0; index < (int)name.length(); index++) {
            sum += name[index];
        }
        return sum % SIZE;
    }

public:
    NameIndex() {
        for (int index = 0; index < SIZE; index++) {
            table[index] = NULL;
        }
    }

    ~NameIndex() {
        for (int index = 0; index < SIZE; index++) {
            NameNode* temp = table[index];
            while (temp != NULL) {
                NameNode* nextnode = temp->next;
                delete temp;
                temp = nextnode;
            }
        }
    }

    void insert(string name, int patientId) {
        name = toLowerText(name);
        int index = hashName(name);

        NameNode* newnode = new NameNode(name, patientId);
        newnode->next = table[index];
        table[index] = newnode;
    }

    // Fills ids[] with every patient whose name matches exactly (capitals ignored)
    int findAll(string name, int ids[], int maxCount) {
        name = toLowerText(name);
        int index = hashName(name);
        int count = 0;

        NameNode* temp = table[index];
        while (temp != NULL && count < maxCount) {
            if (temp->name == name) {
                ids[count] = temp->patientId;
                count++;
            }
            temp = temp->next;
        }
        return count;
    }

    // Removes every entry for this patient (used when a patient is cancelled)
    void remove(int patientId) {
        for (int index = 0; index < SIZE; index++) {
            NameNode* previous = NULL;
            NameNode* temp = table[index];

            while (temp != NULL) {
                if (temp->patientId == patientId) {
                    NameNode* doomed = temp;
                    if (previous == NULL) {
                        table[index] = temp->next;
                    }
                    else {
                        previous->next = temp->next;
                    }
                    temp = temp->next;
                    delete doomed;
                }
                else {
                    previous = temp;
                    temp = temp->next;
                }
            }
        }
    }
};
