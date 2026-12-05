#pragma once
#include <iostream>
#include <string>
using namespace std;

struct HistoryNode {
    int patientId;
    string name;
    string department;
    int priority;
    int servedAt;         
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
