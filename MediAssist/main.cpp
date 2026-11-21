#include "Patient.h"
#include "PatientQueue.h"
#include "MinHeap.h"
int main()
{
    Patient p1(101, "Ali", 20);
    p1.setDetails("Fever", "General Medicine", 2);
    p1.display();

    PatientQueue q;
    cout << "===== MEDIASSIST QUEUE TEST =====" << endl;
    cout << "Test 1: Empty Queue" << endl;
    if (q.isEmpty()) {
        cout << "Queue is empty." << endl;
    }
    cout << "Test 2: Adding Patients" << endl;
    q.enqueue(101);
    q.enqueue(102);
    q.enqueue(103);
    q.display();
    cout << "Test 3: Front Patient" << endl;
    cout << "Front patient ID: " << q.getFront() << endl;
    cout << "Test 4: Remove front patient" << endl;
    cout << "Removed Patient: " << q.dequeue() << endl;
    q.display();
    cout << "Test 5: Remove Specific Patient" << endl;
    if (q.removePatient(103)) {
        cout << "Patient 103 removed." << endl;
    }
    else {
        cout << "Patient not found." << endl;
    }
    q.display();
    cout << "Test 6: Remove Last Patient" << endl;
    cout << "Removed Patient: " << q.dequeue() << endl;
    cout << "Queue" << endl;
    q.display();

    MinHeap h;
    cout << "\n===== MEDIASSIST MIN HEAP TEST =====" << endl;
    cout << "Test 1: Empty Heap" << endl;

    if (h.isEmpty()) {
        cout << "Heap is empty." << endl;
    }
    h.peek();
    cout << "Test 2: Insert Patients" << endl;
    h.insert(101, 3);
    h.insert(102, 1);
    h.insert(103, 4);
    h.insert(104, 2);
    h.display();
    cout << "Test 3: Peek" << endl;
    h.peek();
    cout << "Test 4: Extract Min" << endl;
    cout << "Removed Patient: " << h.extractMin() << endl;
    h.peek();
    cout << "Removed Patient: " << h.extractMin() << endl;
    h.display();
    cout << "Test 5: Equal Priority Test" << endl;
    h.insert(105, 2);
    h.insert(106, 2);
    h.insert(107, 2);
    h.display();
    cout << "Extracting equal priority patients:" << endl;
    cout << "Removed Patient: " << h.extractMin() << endl;
    cout << "Removed Patient: " << h.extractMin() << endl;
    cout << "Removed Patient: " << h.extractMin() << endl;
    cout << "Test 6: Remove Specific Patient" << endl;
    h.insert(108, 3);
    h.insert(109, 1);
    h.insert(110, 4);
    if (h.removePatient(110)) {
        cout << "Patient 110 removed successfully." << endl;
    }
    else {
        cout << "Patient not found." << endl;
    }
    h.display();
    cout << "Test 7: Remove Non-existing Patient" << endl;
    if (h.removePatient(999)) {
        cout << "Patient removed." << endl;
    }
    else {
        cout << "Patient not found." << endl;
    }
    cout << "Test 8: Empty the Heap" << endl;
    while (!h.isEmpty()) {
        cout << "Removed Patient: " << h.extractMin() << endl;
    }
    cout << "Test 9: Extract from Empty Heap" << endl;
    h.extractMin();

}