#include "Patient.h"
#include "PatientQueue.h"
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

}