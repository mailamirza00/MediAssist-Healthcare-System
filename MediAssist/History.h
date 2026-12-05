#pragma once
#include <iostream>
#include <string>
using namespace std;

struct HistoryNode {
    int patientId;
    string name;
    string department;
    int priority;
    int servedAt;          // treatment count when the patient was discharged
    HistoryNode* next;

    HistoryNode(int id, string patientName, string dept, int p, int when) {
        patientId = id;
        name = patientName;
        department = dept;
        priority = p;
        servedAt = when;
        next = NULL;
    }
};

// Linked list where new visits are added at the head, so the newest is first
class TreatmentHistory {
private:
    HistoryNode* head;

public:
    TreatmentHistory() {
        head = NULL;
    }

    ~TreatmentHistory() {
        while (head != NULL) {
            HistoryNode* nextnode = head->next;
            delete head;
            head = nextnode;
        }
    }

    HistoryNode* first() {
        return head;
    }

    void add(int patientId, string name, string dept, int priority, int servedAt) {
        HistoryNode* newnode = new HistoryNode(patientId, name, dept, priority, servedAt);
        newnode->next = head;
        head = newnode;
    }
};
