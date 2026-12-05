#pragma once
#include <iostream>
#include <string>
#include <cstdlib>
#include "Util.h"
#include "Patient.h"
#include "PatientQueue.h"
#include "MinHeap.h"
#include "HashTable.h"
#include "BST.h"
#include "Graph.h"
#include "Doctor.h"
#include "Triage.h"
using namespace std;

class Hospital {
private:
    PatientQueue waitingQueue;   // normal patients (priority 4), FIFO
    MinHeap priorityHeap;        // urgent patients (priority 1 to 3)
    HashTable patientTable;      // patient records
    BST patientTree;             // patient IDs in sorted order
    Graph departmentGraph;       // referral network
    DoctorList doctors;          // doctor linked list
    TriageEngine triage;
    int nextPatientId;

    string askLine(string prompt) {
        string value = "";
        cout << prompt;
        getline(cin, value);
        return value;
    }

    string getDepartmentName(int department) {
        return departmentGraph.getName(department);
    }

    string getDoctorName(int doctorId) {
        DoctorNode* doctor = doctors.find(doctorId);
        if (doctor == NULL) {
            return "Not assigned";
        }
        return doctor->name;
    }

    string getPatientName(int patientId) {
        Patient* patient = patientTable.search(patientId);
        if (patient == NULL) {
            return "?";
        }
        return patient->name;
    }

    int countDoctorsIn(int department) {
        int count = 0;
        DoctorNode* temp = doctors.first();
        while (temp != NULL) {
            if (temp->department == department) {
                count++;
            }
            temp = temp->next;
        }
        return count;
    }

    void findDepartmentsWithDoctors(bool hasDoctor[]) {
        for (int index = 0; index < Graph::SIZE; index++) {
            hasDoctor[index] = false;
        }
        DoctorNode* temp = doctors.first();
        while (temp != NULL) {
            if (temp->available) {
                hasDoctor[temp->department] = true;
            }
            temp = temp->next;
        }
    }

    void assignDoctor(Patient& patient) {
        DoctorNode* doctor = doctors.bestFor(patient.departmentId);
        if (doctor != NULL) {
            patient.doctorId = doctor->id;
            doctor->load++;
        }
    }

    void releaseDoctor(Patient& patient) {
        if (patient.doctorId == -1) {
            return;
        }
        DoctorNode* doctor = doctors.find(patient.doctorId);
        if (doctor != NULL && doctor->load > 0) {
            doctor->load--;
        }
    }

    string patientLine(Patient& patient) {
        return "PAT|" + to_string(patient.id) + "|" + patient.name + "|" + to_string(patient.age) + "|"
            + patient.symptoms + "|" + to_string(patient.departmentId) + "|"
            + getDepartmentName(patient.departmentId) + "|" + to_string(patient.doctorId) + "|"
            + getDoctorName(patient.doctorId) + "|" + to_string(patient.priority) + "|"
            + patient.status + "|" + patient.triageReason + "\n";
    }

    string doctorLine(DoctorNode* doctor) {
        return "DOC|" + to_string(doctor->id) + "|" + doctor->name + "|" + doctor->specialty + "|"
            + to_string(doctor->department) + "|" + getDepartmentName(doctor->department) + "|"
            + (doctor->available ? "1" : "0") + "|" + to_string(doctor->load) + "\n";
    }

    // Writes the full hospital state as text lines for the web frontend
    void writeState(string& out) {
        int freeDoctors = 0;
        int patientCount = 0;
        int queueCount = 0;

        for (int d = 0; d < Graph::SIZE; d++) {
            out += "DEPT|" + to_string(d) + "|" + getDepartmentName(d) + "|" + to_string(countDoctorsIn(d)) + "\n";
            out += "LINK|" + to_string(d) + "|" + departmentGraph.getLinks(d) + "\n";
        }

        DoctorNode* doctor = doctors.first();
        while (doctor != NULL) {
            out += doctorLine(doctor);
            if (doctor->available) {
                freeDoctors++;
            }
            doctor = doctor->next;
        }

        for (int bucket = 0; bucket < patientTable.getBucketCount(); bucket++) {
            HashNode* node = patientTable.getBucket(bucket);
            while (node != NULL) {
                out += patientLine(node->data);
                patientCount++;
                node = node->next;
            }
        }

        QueueNode* qnode = waitingQueue.firstNode();
        while (qnode != NULL) {
            out += "QUEUE|" + to_string(qnode->patientID) + "|" + getPatientName(qnode->patientID) + "\n";
            queueCount++;
            qnode = qnode->next;
        }

        for (int index = 0; index < priorityHeap.getSize(); index++) {
            HeapNode node = priorityHeap.getNode(index);
            out += "HEAP|" + to_string(node.patientID) + "|" + to_string(node.priority) + "|"
                + to_string(node.arrivalOrder) + "|" + getPatientName(node.patientID) + "\n";
        }

        out += "BST|" + patientTree.inorderString() + "\n";
        out += "STAT|" + to_string(patientCount) + "|" + to_string(queueCount) + "|"
            + to_string(priorityHeap.getSize()) + "|" + to_string(freeDoctors) + "\n";
    }

    // ---------- Core operations (shared by the web and the console) ----------

    bool registerPatient(string name, int age, string symptoms, string& message) {
        name = cleanText(trimText(name));
        symptoms = cleanText(trimText(symptoms));

        if (name == "") {
            message = "Patient name is required.";
            return false;
        }
        if (age <= 0 || age > 130) {
            message = "Enter a valid age (1 to 130).";
            return false;
        }
        if (symptoms == "") {
            message = "Describe the symptoms.";
            return false;
        }

        TriageResult result = triage.analyze(symptoms, age);

        // Referral: BFS finds the nearest department that has a free doctor
        bool hasDoctor[Graph::SIZE];
        findDepartmentsWithDoctors(hasDoctor);
        string path = "";
        int found = departmentGraph.findNearest(result.department, hasDoctor, path);
        int target = result.department;
        if (found != -1) {
            target = found;
        }

        Patient patient(nextPatientId, name, age);
        patient.symptoms = symptoms;
        patient.departmentId = target;
        patient.priority = result.priority;
        patient.triageReason = result.reasons;

        if (found == -1) {
            appendPart(patient.triageReason, "No doctor is free in any department, so the patient waits for one");
        }
        else if (found != result.department) {
            appendPart(patient.triageReason, "Referred from " + getDepartmentName(result.department)
                + " to " + getDepartmentName(found) + " (nearest department with a free doctor)");
        }

        assignDoctor(patient);

        if (patient.priority <= 3) {
            patient.status = "Waiting - Priority";
        }
        else {
            patient.status = "Waiting - Normal";
        }

        if (!patientTable.insert(patient)) {
            message = "Internal ID clash, please try again.";
            return false;
        }
        patientTree.insert(patient.id);

        if (patient.priority <= 3) {
            priorityHeap.insert(patient.id, patient.priority);
        }
        else {
            waitingQueue.enqueue(patient.id);
        }

        message = "Patient #" + to_string(patient.id) + " registered and routed to " + getDepartmentName(target) + ".";
        nextPatientId++;
        return true;
    }

    bool treatNext(bool urgent, string& message) {
        int patientId = 0;

        if (urgent) {
            if (priorityHeap.isEmpty()) {
                message = "The priority heap is empty.";
                return false;
            }
            patientId = priorityHeap.extractMin();
        }
        else {
            if (waitingQueue.isEmpty()) {
                message = "The normal queue is empty.";
                return false;
            }
            patientId = waitingQueue.dequeue();
        }

        Patient* patient = patientTable.search(patientId);
        if (patient == NULL) {
            message = "Patient record is missing.";
            return false;
        }

        patient->status = "In Treatment";
        if (patient->doctorId == -1) {
            assignDoctor(*patient);
        }
        message = "Now treating patient #" + to_string(patientId) + " (" + patient->name + ").";
        return true;
    }

    bool dischargePatient(int patientId, string& message) {
        Patient* patient = patientTable.search(patientId);
        if (patient == NULL) {
            message = "Patient not found.";
            return false;
        }
        if (patient->status == "Discharged") {
            message = "Patient is already discharged.";
            return false;
        }

        releaseDoctor(*patient);
        patient->status = "Discharged";
        message = "Patient #" + to_string(patientId) + " discharged.";
        return true;
    }

    bool cancelPatient(int patientId, string& message) {
        Patient* patient = patientTable.search(patientId);
        if (patient == NULL) {
            message = "Patient not found.";
            return false;
        }

        Patient copy = *patient;
        waitingQueue.removePatient(patientId);
        priorityHeap.removePatient(patientId);
        patientTree.remove(patientId);
        patientTable.remove(patientId);

        if (copy.status != "Discharged") {
            releaseDoctor(copy);
        }
        message = "Patient #" + to_string(patientId) + " cancelled.";
        return true;
    }

    bool searchPatient(int patientId, string& message, string& extra) {
        Patient* patient = patientTable.search(patientId);
        if (patient == NULL) {
            message = "No patient with ID " + to_string(patientId) + ".";
            return false;
        }

        string inTree = patientTree.search(patientId) ? "1" : "0";
        message = "Record found.";
        extra = patientLine(*patient) + "INBST|" + inTree + "\n";
        return true;
    }

    bool referral(int from, string& message, string& extra) {
        if (from < 0 || from >= Graph::SIZE) {
            message = "Choose a valid department.";
            return false;
        }

        bool hasDoctor[Graph::SIZE];
        findDepartmentsWithDoctors(hasDoctor);
        string nearestPath = "";
        int found = departmentGraph.findNearest(from, hasDoctor, nearestPath);

        message = "Referral analysis for " + getDepartmentName(from) + ".";
        extra = "BFS|" + departmentGraph.BFS(from) + "\n"
            + "DFS|" + departmentGraph.DFS(from) + "\n"
            + "NEAREST|" + (found == -1 ? string("") : nearestPath) + "\n";
        return true;
    }

    bool addDoctor(string name, string specialty, int department, string& message) {
        name = cleanText(trimText(name));
        specialty = cleanText(trimText(specialty));

        if (name == "") {
            message = "Doctor name is required.";
            return false;
        }
        if (department < 0 || department >= Graph::SIZE) {
            message = "Choose a valid department.";
            return false;
        }
        if (specialty == "") {
            specialty = "General Physician";
        }

        doctors.add(name, specialty, department);
        message = "Doctor added to " + getDepartmentName(department) + ".";
        return true;
    }

    bool toggleDoctor(int doctorId, string& message) {
        DoctorNode* doctor = doctors.find(doctorId);
        if (doctor == NULL) {
            message = "Doctor not found.";
            return false;
        }
        doctor->available = !doctor->available;
        message = doctor->name + (doctor->available ? " is now available." : " is now unavailable.");
        return true;
    }

public:
    Hospital() {
        nextPatientId = 1001;

        doctors.add("Dr. Ayesha Khan", "General Physician", 0);
        doctors.add("Dr. Imran Malik", "Cardiologist", 1);
        doctors.add("Dr. Sana Tariq", "Neurologist", 2);
        doctors.add("Dr. Bilal Raza", "Orthopedic Surgeon", 3);
        doctors.add("Dr. Hina Farooq", "Emergency Physician", 4);
        doctors.add("Dr. Usman Ali", "Emergency Physician", 4);
        doctors.add("Dr. Zara Ahmed", "Pediatrician", 5);
    }

    // Entry point for the web server.
    // Replies start with "OK|message" or "ERR|message", then optional data lines.
    string handleApi(string method, string path, string data) {
        string message = "";
        string extra = "";
        bool success = false;

        if (method == "GET" && path == "/api/state") {
            string state = "";
            writeState(state);
            return "OK|State loaded\n" + state;
        }
        else if (path == "/api/analyze") {
            string symptoms = trimText(getParam(data, "symptoms"));
            if (symptoms == "") {
                message = "Describe the symptoms first.";
            }
            else {
                TriageResult result = triage.analyze(symptoms, atoi(getParam(data, "age").c_str()));
                success = true;
                message = "Triage preview ready.";
                extra = "TRI|" + to_string(result.department) + "|" + getDepartmentName(result.department) + "|"
                    + to_string(result.priority) + "|" + to_string(result.confidence) + "|"
                    + (result.redFlag ? "1" : "0") + "|" + result.reasons + "\n";
            }
        }
        else if (path == "/api/register") {
            success = registerPatient(getParam(data, "name"), atoi(getParam(data, "age").c_str()),
                getParam(data, "symptoms"), message);
        }
        else if (path == "/api/process") {
            success = treatNext(getParam(data, "type") == "heap", message);
        }
        else if (path == "/api/discharge") {
            success = dischargePatient(atoi(getParam(data, "id").c_str()), message);
        }
        else if (path == "/api/cancel") {
            success = cancelPatient(atoi(getParam(data, "id").c_str()), message);
        }
        else if (path == "/api/search") {
            success = searchPatient(atoi(getParam(data, "id").c_str()), message, extra);
        }
        else if (path == "/api/referral") {
            success = referral(atoi(getParam(data, "from").c_str()), message, extra);
        }
        else if (path == "/api/doctor") {
            success = addDoctor(getParam(data, "name"), getParam(data, "specialty"),
                atoi(getParam(data, "department").c_str()), message);
        }
        else if (path == "/api/doctor/toggle") {
            success = toggleDoctor(atoi(getParam(data, "id").c_str()), message);
        }
        else {
            message = "Unknown request.";
        }

        return string(success ? "OK|" : "ERR|") + cleanText(message) + "\n" + extra;
    }

    // Console menu (uses cin and cout)
    void runConsole() {
        int choice = 0;
        string message = "";

        do {
            cout << "\n========== MEDIASSIST CONSOLE ==========" << endl;
            cout << "1. Register Patient" << endl;
            cout << "2. Treat Next Normal Patient" << endl;
            cout << "3. Treat Next Priority Patient" << endl;
            cout << "4. Discharge Patient" << endl;
            cout << "5. Cancel Patient" << endl;
            cout << "6. Search Patient" << endl;
            cout << "7. Display All Patients" << endl;
            cout << "8. Display Waiting Lines" << endl;
            cout << "9. Display Doctors" << endl;
            cout << "10. Add Doctor" << endl;
            cout << "11. Display Patient ID BST" << endl;
            cout << "12. Department BFS, DFS and Referral" << endl;
            cout << "0. Back" << endl;

            cout << "\nEnter your choice: ";
            cin >> choice;
            cin.ignore(10000, '\n');

            if (choice == 1) {
                string name = askLine("Name: ");
                int age = atoi(askLine("Age: ").c_str());
                string symptoms = askLine("Symptoms: ");
                registerPatient(name, age, symptoms, message);
                cout << message << endl;
            }
            else if (choice == 2) {
                treatNext(false, message);
                cout << message << endl;
            }
            else if (choice == 3) {
                treatNext(true, message);
                cout << message << endl;
            }
            else if (choice == 4) {
                dischargePatient(atoi(askLine("Patient ID: ").c_str()), message);
                cout << message << endl;
            }
            else if (choice == 5) {
                cancelPatient(atoi(askLine("Patient ID: ").c_str()), message);
                cout << message << endl;
            }
            else if (choice == 6) {
                Patient* patient = patientTable.search(atoi(askLine("Patient ID: ").c_str()));
                if (patient == NULL) {
                    cout << "Patient not found." << endl;
                }
                else {
                    patient->display();
                }
            }
            else if (choice == 7) {
                for (int bucket = 0; bucket < patientTable.getBucketCount(); bucket++) {
                    HashNode* node = patientTable.getBucket(bucket);
                    while (node != NULL) {
                        cout << "#" << node->data.id << " " << node->data.name
                            << " | " << getDepartmentName(node->data.departmentId)
                            << " | P" << node->data.priority
                            << " | " << node->data.status << endl;
                        node = node->next;
                    }
                }
            }
            else if (choice == 8) {
                cout << "Normal queue: ";
                QueueNode* qnode = waitingQueue.firstNode();
                while (qnode != NULL) {
                    cout << qnode->patientID << " ";
                    qnode = qnode->next;
                }
                cout << "\nPriority heap:" << endl;
                for (int index = 0; index < priorityHeap.getSize(); index++) {
                    HeapNode node = priorityHeap.getNode(index);
                    cout << "  #" << node.patientID << " P" << node.priority << endl;
                }
            }
            else if (choice == 9) {
                DoctorNode* doctor = doctors.first();
                while (doctor != NULL) {
                    cout << doctor->id << " " << doctor->name << " (" << doctor->specialty << ") at "
                        << getDepartmentName(doctor->department) << ", load " << doctor->load
                        << (doctor->available ? ", available" : ", unavailable") << endl;
                    doctor = doctor->next;
                }
            }
            else if (choice == 10) {
                string name = askLine("Doctor name: ");
                string specialty = askLine("Specialty: ");
                cout << "Department index (0 General Medicine, 1 Cardiology, 2 Neurology, 3 Orthopedics, 4 Emergency, 5 Pediatrics): ";
                int department = 0;
                cin >> department;
                cin.ignore(10000, '\n');
                addDoctor(name, specialty, department, message);
                cout << message << endl;
            }
            else if (choice == 11) {
                cout << "Patient IDs in order: " << patientTree.inorderString() << endl;
            }
            else if (choice == 12) {
                cout << "Department index (0 to 5): ";
                int from = 0;
                cin >> from;
                cin.ignore(10000, '\n');
                string extra = "";
                if (referral(from, message, extra)) {
                    cout << message << endl;
                    cout << extra;
                }
                else {
                    cout << message << endl;
                }
            }
            else if (choice != 0) {
                cout << "Invalid choice. Try again." << endl;
            }

        } while (choice != 0);
    }

    // Automated walkthrough for the console demo (pauses so you can narrate)
    void runDemo() {
        string message = "";

        cout << "\n========== MEDIASSIST CONSOLE DEMO ==========" << endl;

        cout << "\nStep 1: Dr. Imran Malik (Cardiology) goes off duty." << endl;
        toggleDoctor(102, message);
        cout << message << endl;
        askLine("Press Enter to continue...");

        cout << "\nStep 2: Register patients. AI triage picks the department and priority." << endl;
        registerPatient("Ali Raza", 45, "severe chest pain and shortness of breath", message);
        cout << message << endl;
        registerPatient("Sara Khan", 8, "fever and cough for three days", message);
        cout << message << endl;
        registerPatient("Bilal Ahmed", 30, "headache and tingling in hands", message);
        cout << message << endl;
        registerPatient("Hina Malik", 70, "moderate knee pain", message);
        cout << message << endl;
        registerPatient("Omar Farooq", 25, "cold and mild cough", message);
        cout << message << endl;
        registerPatient("Zain Shah", 35, "severe bleeding after an accident", message);
        cout << message << endl;
        askLine("Press Enter to continue...");

        cout << "\nStep 3: Waiting lines." << endl;
        cout << "Normal queue (FIFO): ";
        QueueNode* qnode = waitingQueue.firstNode();
        while (qnode != NULL) {
            cout << qnode->patientID << " ";
            qnode = qnode->next;
        }
        cout << endl;
        cout << "Urgent heap (stored in heap array order):" << endl;
        for (int index = 0; index < priorityHeap.getSize(); index++) {
            HeapNode node = priorityHeap.getNode(index);
            cout << "  #" << node.patientID << " P" << node.priority << endl;
        }
        askLine("Press Enter to continue...");

        cout << "\nStep 4: BST keeps patient IDs in sorted order." << endl;
        cout << "In-order: " << patientTree.inorderString() << endl;
        askLine("Press Enter to continue...");

        cout << "\nStep 5: Treat the most urgent patient (min-heap extract)." << endl;
        treatNext(true, message);
        cout << message << endl;

        cout << "\nStep 6: Discharge one patient and cancel another." << endl;
        dischargePatient(1001, message);
        cout << message << endl;
        cancelPatient(1005, message);
        cout << message << endl;
        askLine("Press Enter to continue...");

        cout << "\nStep 7: Department graph (BFS, DFS and nearest free doctor)." << endl;
        cout << "BFS from General Medicine: " << departmentGraph.BFS(0) << endl;
        cout << "DFS from General Medicine: " << departmentGraph.DFS(0) << endl;
        bool hasDoctor[Graph::SIZE];
        findDepartmentsWithDoctors(hasDoctor);
        string path = "";
        departmentGraph.findNearest(1, hasDoctor, path);
        cout << "Nearest free doctor from Cardiology: " << path << endl;
        askLine("Press Enter to continue...");

        cout << "\nStep 8: Doctor workload (linked list)." << endl;
        DoctorNode* doctor = doctors.first();
        while (doctor != NULL) {
            cout << "  " << doctor->name << " (" << getDepartmentName(doctor->department)
                << ") load " << doctor->load
                << (doctor->available ? ", available" : ", unavailable") << endl;
            doctor = doctor->next;
        }

        cout << "\nDemo complete. Choose 1 in the main menu to open the web dashboard." << endl;
    }
};