#pragma once
#include <iostream>
#include <string>
#include <cstdlib>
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
public:
    static const int SIZE = 6;

private:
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

    void appendName(string& out, int index) {
        if (out != "") {
            out += ">";
        }
        out += names[index];
    }

    void DFSVisit(int current, bool visited[], string& out) {
        visited[current] = true;
        appendName(out, current);

        GraphNode* temp = adj[current];
        while (temp != NULL) {
            if (!visited[temp->department]) {
                DFSVisit(temp->department, visited, out);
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
        names[5] = "Pediatrics";

        for (int i = 0; i < SIZE; i++) {
            adj[i] = NULL;
        }

        addEdge(0, 1);
        addEdge(0, 3);
        addEdge(0, 4);
        addEdge(0, 5);
        addEdge(1, 4);
        addEdge(2, 4);
        addEdge(3, 4);
        addEdge(5, 4);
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

    int getSize() {
        return SIZE;
    }

    string getName(int index) {
        if (!validIndex(index)) {
            return "Unassigned";
        }
        return names[index];
    }

    string getLinks(int index) {
        string out = "";
        GraphNode* temp = adj[index];
        while (temp != NULL) {
            if (out != "") {
                out += ",";
            }
            out += to_string(temp->department);
            temp = temp->next;
        }
        return out;
    }

    void addEdge(int first, int second) {
        if (!validIndex(first) || !validIndex(second) || first == second || hasEdge(first, second)) {
            return;
        }

        GraphNode* newnode = new GraphNode(second);
        newnode->next = adj[first];
        adj[first] = newnode;

        GraphNode* newnode2 = new GraphNode(first);
        newnode2->next = adj[second];
        adj[second] = newnode2;
    }

    // Breadth-first traversal (uses an array as a queue)
    string BFS(int start) {
        string out = "";
        if (!validIndex(start)) {
            return out;
        }

        bool visited[SIZE] = { false };
        int queue[SIZE];
        int front = 0;
        int rear = 0;

        visited[start] = true;
        queue[rear] = start;
        rear++;

        while (front < rear) {
            int current = queue[front];
            front++;
            appendName(out, current);

            GraphNode* temp = adj[current];
            while (temp != NULL) {
                if (!visited[temp->department]) {
                    visited[temp->department] = true;
                    queue[rear] = temp->department;
                    rear++;
                }
                temp = temp->next;
            }
        }
        return out;
    }

    // Depth-first traversal (recursive)
    string DFS(int start) {
        string out = "";
        if (!validIndex(start)) {
            return out;
        }

        bool visited[SIZE] = { false };
        DFSVisit(start, visited, out);
        return out;
    }

    // BFS from start to the nearest department marked in target.
    // Returns that department index (or -1) and fills path with the route.
    int findNearest(int start, bool target[], string& path) {
        path = "";
        if (!validIndex(start)) {
            return -1;
        }

        int parent[SIZE];
        bool visited[SIZE] = { false };
        int queue[SIZE];
        int front = 0;
        int rear = 0;

        for (int i = 0; i < SIZE; i++) {
            parent[i] = -1;
        }

        visited[start] = true;
        queue[rear] = start;
        rear++;

        while (front < rear) {
            int current = queue[front];
            front++;

            if (target[current]) {
                int route[SIZE];
                int count = 0;
                for (int v = current; v != -1; v = parent[v]) {
                    route[count] = v;
                    count++;
                }
                for (int i = count - 1; i >= 0; i--) {
                    appendName(path, route[i]);
                }
                return current;
            }

            GraphNode* temp = adj[current];
            while (temp != NULL) {
                if (!visited[temp->department]) {
                    visited[temp->department] = true;
                    parent[temp->department] = current;
                    queue[rear] = temp->department;
                    rear++;
                }
                temp = temp->next;
            }
        }
        return -1;
    }
};