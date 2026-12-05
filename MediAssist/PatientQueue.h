#pragma once
#include <iostream>
using namespace std;

struct QueueNode {
    int patientID;
    QueueNode* next;

    QueueNode(int id) {
        patientID = id;
        next = nullptr;
    }
};

class PatientQueue {
private:
    QueueNode* front;
    QueueNode* rear;

public:
    PatientQueue() {
        front = nullptr;
        rear = nullptr;
    }

    bool isEmpty() {
        return front == nullptr;
    }

    QueueNode* firstNode() {
        return front;
    }

    void enqueue(int id) {
        QueueNode* newnode = new QueueNode(id);

        if (isEmpty()) {
            front = newnode;
            rear = newnode;
        }
        else {
            rear->next = newnode;
            rear = newnode;
        }

        cout << "Patient " << id << " added to waiting queue." << endl;
    }

    int dequeue() {
        if (isEmpty()) {
            cout << "Queue is empty." << endl;
            return -1;
        }

        QueueNode* temp = front;
        int id = temp->patientID;
        front = front->next;

        if (front == nullptr) {
            rear = nullptr;
        }
        delete temp;
        return id;
    }

    int getFront() {
        if (isEmpty()) {
            cout << "Queue is empty." << endl;
            return -1;
        }
        return front->patientID;
    }

    void display() {
        if (isEmpty()) {
            cout << "Queue is empty." << endl;
            return;
        }

        QueueNode* temp = front;
        cout << "\nWaiting Queue: ";
        while (temp != nullptr) {
            cout << temp->patientID << " ";
            temp = temp->next;
        }
        cout << endl;
    }

    bool removePatient(int id) {
        if (isEmpty()) {
            return false;
        }
        QueueNode* temp = front;
        QueueNode* previous = nullptr;
        while (temp != nullptr) {
            if (temp->patientID == id) {
                if (previous == nullptr) {
                    front = temp->next;
                }
                else {
                    previous->next = temp->next;
                }
                if (temp == rear) {
                    rear = previous;
                }
                delete temp;
                return true;
            }
            previous = temp;
            temp = temp->next;
        }
        return false;
    }

    ~PatientQueue() {
        while (!isEmpty()) {
            dequeue();
        }
    }
};