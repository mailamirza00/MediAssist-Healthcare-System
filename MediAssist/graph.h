#pragma once
#include <iostream>
#include <string>
using namespace std;

struct GraphNode {
    int department;
    GraphNode* next;

    GraphNode(int d) {
        department = d;
        next = NULL;
    }
};

class Graph {
private:
    static const int SIZE = 5;

    string names[SIZE];
    GraphNode* adj[SIZE];

    bool validIndex(int index) {
        return index >= 0 && index < SIZE;
    }

    bool hasEdge(int first, int second) {
        GraphNode* temp = adj[first];

        while (temp != NULL) {
            if (temp->department == second) {
                return true;
            }

            temp = temp->next;
        }

        return false;
    }

    void DFSVisit(int current, bool visited[]) {
        visited[current] = true;

        cout << names[current] << endl;

        GraphNode* temp = adj[current];

        while (temp != NULL) {
            int nextDepartment = temp->department;

            if (!visited[nextDepartment]) {
                DFSVisit(nextDepartment, visited);
            }

            temp = temp->next;
        }
    }

public:
    Graph() {
        names[0] = "General Medicine";
        names[1] = "Cardiology";
        names[2] = "Neurology";
        names[3] = "Orthopedics";
        names[4] = "Emergency";

        for (int i = 0; i < SIZE; i++) {
            adj[i] = NULL;
        }

        addEdge(0, 1);
        addEdge(0, 3);
        addEdge(0, 4);
        addEdge(1, 4);
        addEdge(2, 4);
    }

    void addEdge(int first, int second) {
        if (!validIndex(first) || !validIndex(second)) {
            cout << "Invalid department index." << endl;
            return;
        }

        if (first == second || hasEdge(first, second)) {
            return;
        }

        GraphNode* newnode = new GraphNode(second);
        newnode->next = adj[first];
        adj[first] = newnode;

        GraphNode* newnode2 = new GraphNode(first);
        newnode2->next = adj[second];
        adj[second] = newnode2;
    }

    void displayGraph() {
        cout << "\nHospital Department Network:\n";

        for (int i = 0; i < SIZE; i++) {
            cout << names[i] << " -> ";

            GraphNode* temp = adj[i];

            while (temp != NULL) {
                cout << names[temp->department] << " -> ";
                temp = temp->next;
            }

            cout << "NULL" << endl;
        }
    }

    void BFS(int start) {
        if (!validIndex(start)) {
            cout << "Invalid starting department." << endl;
            return;
        }

        bool visited[SIZE] = { false };
        int queue[SIZE];

        int front = 0;
        int rear = 0;

        visited[start] = true;
        queue[rear] = start;
        rear++;

        cout << "\nBFS Traversal:\n";

        while (front < rear) {
            int current = queue[front];
            front++;

            cout << names[current] << endl;

            GraphNode* temp = adj[current];

            while (temp != NULL) {
                int nextDepartment = temp->department;

                if (!visited[nextDepartment]) {
                    visited[nextDepartment] = true;

                    queue[rear] = nextDepartment;
                    rear++;
                }

                temp = temp->next;
            }
        }
    }

    void DFS(int start) {
        if (!validIndex(start)) {
            cout << "Invalid starting department." << endl;
            return;
        }

        bool visited[SIZE] = { false };

        cout << "\nDFS Traversal:\n";

        DFSVisit(start, visited);
    }

    ~Graph() {
        for (int i = 0; i < SIZE; i++) {
            GraphNode* temp = adj[i];

            while (temp != NULL) {
                GraphNode* nextnode = temp->next;

                delete temp;

                temp = nextnode;
            }
        }
    }
};