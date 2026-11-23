
#pragma once
#include <iostream>
#include "Patient.h"
using namespace std;

struct HashNode {
    Patient data;
    HashNode* next;

    HashNode(Patient p) {
        data = p;
        next = NULL;
    }
};

class HashTable {
private:
    static const int SIZE = 10;

    HashNode* table[SIZE];

    int hashFunction(int id) {
        return (id % SIZE + SIZE) % SIZE;
    }

public:
    HashTable() {
        for (int index = 0; index < SIZE; index++) {
            table[index] = NULL;
        }
    }

    bool insert(Patient p) {
        int index = hashFunction(p.id);

        HashNode* temp = table[index];

        while (temp != NULL) {
            if (temp->data.id == p.id) {
                cout << "Patient ID already exists." << endl;
                return false;
            }

            temp = temp->next;
        }

        HashNode* newnode = new HashNode(p);

        newnode->next = table[index];
        table[index] = newnode;

        cout << "Patient record inserted successfully." << endl;

        return true;
    }

    Patient* search(int id) {
        int index = hashFunction(id);

        HashNode* temp = table[index];

        while (temp != NULL) {
            if (temp->data.id == id) {
                return &temp->data;
            }

            temp = temp->next;
        }

        return NULL;
    }

    bool remove(int id) {
        int index = hashFunction(id);

        HashNode* temp = table[index];
        HashNode* previous = NULL;

        while (temp != NULL) {
            if (temp->data.id == id) {

                if (previous == NULL) {
                    table[index] = temp->next;
                }
                else {
                    previous->next = temp->next;
                }

                delete temp;

                cout << "Patient record deleted." << endl;
                return true;
            }

            previous = temp;
            temp = temp->next;
        }

        cout << "Patient not found." << endl;
        return false;
    }

    void displayAll() {
        for (int index = 0; index < SIZE; index++) {

            HashNode* temp = table[index];

            if (temp != NULL) {
                cout << "\nIndex " << index << ": ";

                while (temp != NULL) {
                    cout << temp->data.id << " -> ";
                    temp = temp->next;
                }

                cout << "NULL" << endl;
            }
        }
    }

    void displayAllRecords() {
        bool found = false;

        for (int index = 0; index < SIZE; index++) {
            HashNode* temp = table[index];

            while (temp != NULL) {
                temp->data.display();
                temp = temp->next;
                found = true;
            }
        }

        if (!found) {
            cout << "No patient records found." << endl;
        }
    }

    ~HashTable() {
        for (int index = 0; index < SIZE; index++) {

            HashNode* temp = table[index];

            while (temp != NULL) {
                HashNode* nextnode = temp->next;
                delete temp;
                temp = nextnode;
            }
        }
    }
};

