#pragma once
#include <iostream>
#include <string>
#include "Patient.h"
#include "PatientQueue.h"
#include "MinHeap.h"
#include "HashTable.h"
#include "BST.h"
#include "Graph.h"

using namespace std;

class Hospital {
private:
    PatientQueue waitingQueue;
    MinHeap priorityHeap;
    HashTable patientTable;
    BST patientTree;
    Graph departmentGraph;

public:
    void registerPatient() {
        int id, age, priority, choice;
        string name, symptoms, department;

        cout << "\nEnter Patient ID: ";
        cin >> id;

        if (patientTable.search(id) != NULL) {
            cout << "Patient ID already exists." << endl;
            return;
        }

        cout << "Enter Name: ";
        cin.ignore(10000, '\n');
        getline(cin, name);

        cout << "Enter Age: ";
        cin >> age;

        if (age <= 0) {
            cout << "Invalid age." << endl;
            return;
        }

        cout << "Enter Symptoms: ";
        cin.ignore(10000, '\n');
        getline(cin, symptoms);

        cout << "Enter Department: ";
        getline(cin, department);

        cout << "\nSelect Waiting Type:" << endl;
        cout << "1. Normal Waiting Queue" << endl;
        cout << "2. Priority Heap" << endl;
        cout << "Choice: ";
        cin >> choice;

        if (choice != 1 && choice != 2) {
            cout << "Invalid choice." << endl;
            return;
        }

        priority = 4;

        if (choice == 2) {
            cout << "Enter Priority (1-4): ";
            cin >> priority;

            if (priority < 1 || priority > 4) {
                cout << "Invalid priority." << endl;
                return;
            }
        }

        Patient p(id, name, age);
        p.setDetails(symptoms, department, priority);

        if (choice == 1) {
            p.updateStatus("Waiting - Normal");
        }
        else {
            p.updateStatus("Waiting - Priority");
        }

        if (patientTable.insert(p)) {
            patientTree.insert(id);

            if (choice == 1) {
                waitingQueue.enqueue(id);
            }
            else {
                priorityHeap.insert(id, priority);
            }

            cout << "\nPatient registered successfully." << endl;
        }
    }

    void searchPatient() {
        int id;

        cout << "\nEnter Patient ID to search: ";
        cin >> id;

        Patient* p = patientTable.search(id);

        if (p == NULL) {
            cout << "Patient not found." << endl;
        }
        else {
            p->display();
        }
    }

    void displayAllPatients() {
        cout << "\n========== ALL PATIENTS ==========" << endl;
        patientTable.displayAllRecords();
    }

    void processNormalPatient() {
        if (waitingQueue.isEmpty()) {
            cout << "Normal waiting queue is empty." << endl;
            return;
        }

        int id = waitingQueue.dequeue();

        Patient* p = patientTable.search(id);

        if (p != NULL) {
            p->updateStatus("In Treatment");

            cout << "\nNext normal patient:" << endl;
            p->display();
        }
    }

    void processPriorityPatient() {
        if (priorityHeap.isEmpty()) {
            cout << "Priority heap is empty." << endl;
            return;
        }

        int id = priorityHeap.extractMin();

        Patient* p = patientTable.search(id);

        if (p != NULL) {
            p->updateStatus("In Treatment");

            cout << "\nNext priority patient:" << endl;
            p->display();
        }
    }

    void cancelPatient() {
        int id;

        cout << "\nEnter Patient ID to cancel: ";
        cin >> id;

        Patient* p = patientTable.search(id);

        if (p == NULL) {
            cout << "Patient not found." << endl;
            return;
        }

        waitingQueue.removePatient(id);
        priorityHeap.removePatient(id);
        patientTree.remove(id);
        patientTable.remove(id);

        cout << "Patient cancelled successfully." << endl;
    }

    void displayWaitingQueue() {
        waitingQueue.display();
    }

    void displayPriorityHeap() {
        priorityHeap.display();
    }

    void searchPatientBST() {
        int id;

        cout << "\nEnter Patient ID to search in BST: ";
        cin >> id;

        if (patientTree.search(id)) {
            cout << "Patient ID exists in BST." << endl;

            Patient* p = patientTable.search(id);

            if (p != NULL) {
                p->display();
            }
        }
        else {
            cout << "Patient ID not found in BST." << endl;
        }
    }

    void displayBST() {
        patientTree.inorder();
    }

    void displayDepartmentNetwork() {
        departmentGraph.displayGraph();
    }

    void departmentBFS() {
        int start;

        cout << "\nDepartment Indexes:" << endl;
        cout << "0. General Medicine" << endl;
        cout << "1. Cardiology" << endl;
        cout << "2. Neurology" << endl;
        cout << "3. Orthopedics" << endl;
        cout << "4. Emergency" << endl;

        cout << "Enter starting department index: ";
        cin >> start;

        departmentGraph.BFS(start);
    }

    void departmentDFS() {
        int start;

        cout << "\nDepartment Indexes:" << endl;
        cout << "0. General Medicine" << endl;
        cout << "1. Cardiology" << endl;
        cout << "2. Neurology" << endl;
        cout << "3. Orthopedics" << endl;
        cout << "4. Emergency" << endl;

        cout << "Enter starting department index: ";
        cin >> start;

        departmentGraph.DFS(start);
    }

    void run() {
        int choice;

        do {
            cout << "\n========== MEDIASSIST ==========" << endl;
            cout << "1. Register Patient" << endl;
            cout << "2. Search Patient" << endl;
            cout << "3. Display All Patients" << endl;
            cout << "4. Process Normal Waiting Patient" << endl;
            cout << "5. Process Priority Patient" << endl;
            cout << "6. Display Normal Waiting Queue" << endl;
            cout << "7. Display Priority Heap" << endl;
            cout << "8. Cancel Patient" << endl;
            cout << "9. Search Patient in BST" << endl;
            cout << "10. Display BST" << endl;
            cout << "11. Display Department Network" << endl;
            cout << "12. Department BFS" << endl;
            cout << "13. Department DFS" << endl;
            cout << "0. Exit" << endl;

            cout << "\nEnter your choice: ";
            cin >> choice;

            switch (choice) {
            case 1:
                registerPatient();
                break;

            case 2:
                searchPatient();
                break;

            case 3:
                displayAllPatients();
                break;

            case 4:
                processNormalPatient();
                break;

            case 5:
                processPriorityPatient();
                break;

            case 6:
                displayWaitingQueue();
                break;

            case 7:
                displayPriorityHeap();
                break;

            case 8:
                cancelPatient();
                break;

            case 9:
                searchPatientBST();
                break;

            case 10:
                displayBST();
                break;

            case 11:
                displayDepartmentNetwork();
                break;

            case 12:
                departmentBFS();
                break;

            case 13:
                departmentDFS();
                break;

            case 0:
                cout << "Thank you for using MediAssist." << endl;
                break;

            default:
                cout << "Invalid choice. Try again." << endl;
            }

        } while (choice != 0);
    }
};


