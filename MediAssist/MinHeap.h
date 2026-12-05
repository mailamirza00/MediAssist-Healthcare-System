#pragma once
#include <iostream>
using namespace std;

struct HeapNode {
    int patientID;
    int priority;
    int arrivalOrder;
};

class MinHeap {
private:
    static const int MAX = 100;
    HeapNode heap[MAX];
    int size;
    int nextOrder;

    bool hasHigherPriority(int first, int second) {
        if (heap[first].priority < heap[second].priority) {
            return true;
        }

        if (heap[first].priority == heap[second].priority &&
            heap[first].arrivalOrder < heap[second].arrivalOrder) {
            return true;
        }
        return false;
    }

    void swapNodes(int first, int second) {
        HeapNode temp = heap[first];
        heap[first] = heap[second];
        heap[second] = temp;
    }

    void heapifyDown(int index) {
        int smallest = index;
        int left = 2 * index + 1;
        int right = 2 * index + 2;
        if (left < size && hasHigherPriority(left, smallest)) {
            smallest = left;
        }
        if (right < size && hasHigherPriority(right, smallest)) {
            smallest = right;
        }
        if (smallest != index) {
            swapNodes(index, smallest);
            heapifyDown(smallest);
        }
    }

public:
    MinHeap() {
        size = 0;
        nextOrder = 0;
    }

    bool isEmpty() {
        return size == 0;
    }

    int getSize() {
        return size;
    }

    HeapNode getNode(int index) {
        return heap[index];
    }

    void insert(int id, int p) {
        if (size == MAX) {
            cout << "Priority Heap is full." << endl;
            return;
        }

        if (p < 1 || p > 4) {
            cout << "Invalid priority." << endl;
            return;
        }

        heap[size].patientID = id;
        heap[size].priority = p;
        heap[size].arrivalOrder = nextOrder;
        nextOrder++;

        int current = size;
        size++;

        while (current > 0) {
            int parent = (current - 1) / 2;

            if (hasHigherPriority(current, parent)) {
                swapNodes(current, parent);
                current = parent;
            }
            else {
                break;
            }
        }
        cout << "Patient " << id << " added to priority heap." << endl;
    }

    int extractMin() {
        if (isEmpty()) {
            cout << "Priority Heap is empty." << endl;
            return -1;
        }
        int id = heap[0].patientID;
        heap[0] = heap[size - 1];
        size--;
        if (size > 0) {
            heapifyDown(0);
        }
        return id;
    }

    void peek() {
        if (isEmpty()) {
            cout << "Priority Heap is empty." << endl;
            return;
        }
        cout << "Next patient: " << heap[0].patientID << endl;
        cout << "Priority: " << heap[0].priority << endl;
    }

    bool removePatient(int id) {
        int position = -1;
        for (int index = 0; index < size; index++) {
            if (heap[index].patientID == id) {
                position = index;
                break;
            }
        }
        if (position == -1) {
            return false;
        }
        heap[position] = heap[size - 1];
        size--;

        if (position < size) {
            int current = position;
            while (current > 0) {
                int parent = (current - 1) / 2;
                if (hasHigherPriority(current, parent)) {
                    swapNodes(current, parent);
                    current = parent;
                }
                else {
                    break;
                }
            }
            heapifyDown(current);
        }
        return true;
    }
    // Changes the priority of a patient already in the heap (used by aging)
    bool changePriority(int id, int newPriority) {
        if (newPriority < 1 || newPriority > 4) {
            return false;
        }

        int position = -1;
        for (int index = 0; index < size; index++) {
            if (heap[index].patientID == id) {
                position = index;
                break;
            }
        }
        if (position == -1) {
            return false;
        }

        heap[position].priority = newPriority;

        // A smaller number is more urgent, so the node may need to move up
        int current = position;
        while (current > 0) {
            int parent = (current - 1) / 2;
            if (hasHigherPriority(current, parent)) {
                swapNodes(current, parent);
                current = parent;
            }
            else {
                break;
            }
        }
        return true;
    }

    void display() {
        if (isEmpty()) {
            cout << "Priority Heap is empty." << endl;
            return;
        }
        cout << "\nPriority Heap:" << endl;

        for (int i = 0; i < size; i++) {
            cout << "Patient ID: " << heap[i].patientID;
            cout << " | Priority: " << heap[i].priority << endl;
        }
    }
};