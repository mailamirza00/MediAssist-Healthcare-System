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
#include "Appointment.h"
#include "NameIndex.h"
#include "History.h"
using namespace std;

class Hospital {
private:
    static const int AGE_AFTER = 3;    // treatments before a waiting urgent patient is raised one level

    PatientQueue waitingQueue;         // normal patients (priority 4), FIFO
    MinHeap priorityHeap;              // urgent patients (priority 1 to 3)
    HashTable patientTable;            // patient records, looked up by ID
    BST patientTree;                   // patient IDs in sorted order
    Graph departmentGraph;             // referral network
    DoctorList doctors;                // doctor linked list
    TriageEngine triage;
    AppointmentList appointments;      // appointment linked list
    NameIndex nameIndex;               // hash table keyed by name
    TreatmentHistory history;          // linked list of discharged visits
    int nextPatientId;
    int treatmentClock;                // counts treatments done, used for aging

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

    bool isValidSlot(string slot) {
        if (slot == "09:00" || slot == "10:00" || slot == "11:00" || slot == "14:00" || slot == "15:00") {
            return true;
        }
        return false;
    }

    // Raises the priority of an urgent patient who has waited AGE_AFTER treatments.
    // Each patient is raised at most once, so nobody is pushed to P1 by accident.
    void ageWaitingPatients() {
        for (int index = 0; index < priorityHeap.getSize(); index++) {
            HeapNode node = priorityHeap.getNode(index);
            Patient* patient = patientTable.search(node.patientID);

            if (patient == NULL || patient->aged || node.priority <= 1) {
                continue;
            }
            if (treatmentClock - patient->registeredAt >= AGE_AFTER) {
                priorityHeap.changePriority(node.patientID, node.priority - 1);
                patient->priority = node.priority - 1;
                patient->aged = true;
                appendPart(patient->triageReason, "Waited " + to_string(AGE_AFTER)
                    + " treatments, so priority raised to P" + to_string(patient->priority));
            }
        }
    }

    // Counts active (not discharged) patients by department and by priority
    void countActive(int deptCount[], int prioCount[]) {
        for (int d = 0; d < Graph::SIZE; d++) {
            deptCount[d] = 0;
        }
        for (int p = 0; p < 4; p++) {
            prioCount[p] = 0;
        }

        for (int bucket = 0; bucket < patientTable.getBucketCount(); bucket++) {
            HashNode* node = patientTable.getBucket(bucket);
            while (node != NULL) {
                if (node->data.status != "Discharged") {
                    if (node->data.departmentId >= 0 && node->data.departmentId < Graph::SIZE) {
                        deptCount[node->data.departmentId]++;
                    }
                    if (node->data.priority >= 1 && node->data.priority <= 4) {
                        prioCount[node->data.priority - 1]++;
                    }
                }
                node = node->next;
            }
        }
    }

    string joinCounts(int values[], int count) {
        string out = "";
        for (int index = 0; index < count; index++) {
            if (index > 0) {
                out += ",";
            }
            out += to_string(values[index]);
        }
        return out;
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

    // Writes the core state for the web dashboard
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

    // Writes appointments, history and statistics for the records page
    void writeExtras(string& out) {
        AppointmentNode* appt = appointments.first();
        while (appt != NULL) {
            out += "APPT|" + to_string(appt->appointmentId) + "|" + getPatientName(appt->patientId) + "|"
                + to_string(appt->patientId) + "|" + getDoctorName(appt->doctorId) + "|"
                + to_string(appt->doctorId) + "|" + appt->date + "|" + appt->slot + "|" + appt->status + "\n";
            appt = appt->next;
        }

        HistoryNode* visit = history.first();
        while (visit != NULL) {
            out += "HIST|" + to_string(visit->patientId) + "|" + visit->name + "|" + visit->department + "|"
                + to_string(visit->priority) + "|" + to_string(visit->servedAt) + "\n";
            visit = visit->next;
        }

        int deptCount[Graph::SIZE];
        int prioCount[4];
        countActive(deptCount, prioCount);
        out += "STATS|" + joinCounts(deptCount, Graph::SIZE) + "|" + joinCounts(prioCount, 4) + "\n";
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
        patient.registeredAt = treatmentClock;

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
        nameIndex.insert(patient.name, patient.id);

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
        ageWaitingPatients();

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

        treatmentClock++;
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
        history.add(patient->id, patient->name, getDepartmentName(patient->departmentId),
            patient->priority, treatmentClock);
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
        nameIndex.remove(patientId);
        appointments.cancelForPatient(patientId);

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

    // Finds all patients with exactly this name using the name hash table
    bool findByName(string name, string& message, string& extra) {
        name = cleanText(trimText(name));
        if (name == "") {
            message = "Type a name to search.";
            return false;
        }

        int ids[50];
        int count = nameIndex.findAll(name, ids, 50);
        message = "Found " + to_string(count) + " record(s) for " + name + ".";

        for (int index = 0; index < count; index++) {
            Patient* patient = patientTable.search(ids[index]);
            if (patient != NULL) {
                extra += "HIT|" + to_string(patient->id) + "|" + patient->name + "|"
                    + getDepartmentName(patient->departmentId) + "\n";
            }
        }
        return true;
    }

    // Lists every patient ID from low to high using the BST
    bool rangeSearch(int low, int high, string& message, string& extra) {
        if (low > high) {
            message = "The first ID must be smaller than the second.";
            return false;
        }
        message = "Patient IDs from " + to_string(low) + " to " + to_string(high) + ".";
        extra = "RANGE|" + patientTree.rangeString(low, high) + "\n";
        return true;
    }

    bool bookAppointment(int patientId, int doctorId, string date, string slot, string& message) {
        date = trimText(date);
        slot = trimText(slot);

        Patient* patient = patientTable.search(patientId);
        if (patient == NULL) {
            message = "Patient not found.";
            return false;
        }
        if (patient->status == "Discharged") {
            message = "This patient has already been discharged.";
            return false;
        }

        DoctorNode* doctor = doctors.find(doctorId);
        if (doctor == NULL) {
            message = "Doctor not found.";
            return false;
        }
        if (!doctor->available) {
            message = doctor->name + " is unavailable.";
            return false;
        }

        if (date.length() != 10 || date[4] != '-' || date[7] != '-') {
            message = "Date must look like 2026-12-10.";
            return false;
        }
        if (!isValidSlot(slot)) {
            message = "Choose a slot: 09:00, 10:00, 11:00, 14:00 or 15:00.";
            return false;
        }
        if (appointments.isDoctorBusy(doctorId, date, slot)) {
            message = "Doctor is already booked at that date and time.";
            return false;
        }

        int appointmentId = appointments.add(patientId, doctorId, date, slot);
        message = "Appointment #" + to_string(appointmentId) + " booked with " + doctor->name
            + " on " + date + " at " + slot + ".";
        return true;
    }

    bool cancelAppointment(int appointmentId, string& message) {
        if (!appointments.cancel(appointmentId)) {
            message = "Appointment not found or already cancelled.";
            return false;
        }
        message = "Appointment #" + to_string(appointmentId) + " cancelled.";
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

    // ---------- Console views ----------

    void showAppointments() {
        AppointmentNode* appt = appointments.first();
        if (appt == NULL) {
            cout << "No appointments yet." << endl;
            return;
        }
        while (appt != NULL) {
            cout << "#" << appt->appointmentId << " " << getPatientName(appt->patientId)
                << " with " << getDoctorName(appt->doctorId)
                << " on " << appt->date << " at " << appt->slot
                << " [" << appt->status << "]" << endl;
            appt = appt->next;
        }
    }

    void showHistory() {
        HistoryNode* visit = history.first();
        if (visit == NULL) {
            cout << "No discharged patients yet." << endl;
            return;
        }
        while (visit != NULL) {
            cout << "Patient #" << visit->patientId << " " << visit->name
                << " | " << visit->department << " | P" << visit->priority
                << " | discharged at treatment " << visit->servedAt << endl;
            visit = visit->next;
        }
    }

    void showStatistics() {
        int deptCount[Graph::SIZE];
        int prioCount[4];
        countActive(deptCount, prioCount);

        cout << "Active patients by department:" << endl;
        for (int d = 0; d < Graph::SIZE; d++) {
            cout << "  " << getDepartmentName(d) << ": " << deptCount[d] << endl;
        }
        cout << "Active patients by priority:" << endl;
        for (int p = 0; p < 4; p++) {
            cout << "  P" << (p + 1) << ": " << prioCount[p] << endl;
        }
    }

public:
    Hospital() {
        nextPatientId = 1001;
        treatmentClock = 0;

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
        else if (method == "GET" && path == "/api/extras") {
            string extras = "";
            writeExtras(extras);
            return "OK|Records loaded\n" + extras;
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
        else if (path == "/api/findname") {
            success = findByName(getParam(data, "name"), message, extra);
        }
        else if (path == "/api/range") {
            success = rangeSearch(atoi(getParam(data, "from").c_str()), atoi(getParam(data, "to").c_str()),
                message, extra);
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
        else if (path == "/api/appt/book") {
            success = bookAppointment(atoi(getParam(data, "patient").c_str()),
                atoi(getParam(data, "doctor").c_str()),
                getParam(data, "date"), getParam(data, "slot"), message);
        }
        else if (path == "/api/appt/cancel") {
            success = cancelAppointment(atoi(getParam(data, "id").c_str()), message);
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
            cout << "6. Search Patient by ID" << endl;
            cout << "7. Display All Patients" << endl;
            cout << "8. Display Waiting Lines" << endl;
            cout << "9. Display Doctors" << endl;
            cout << "10. Add Doctor" << endl;
            cout << "11. Display Patient ID BST" << endl;
            cout << "12. Department BFS, DFS and Referral" << endl;
            cout << "13. Book Appointment" << endl;
            cout << "14. Cancel Appointment" << endl;
            cout << "15. Show Appointments" << endl;
            cout << "16. Find Patient by Name" << endl;
            cout << "17. Patient ID Range (BST)" << endl;
            cout << "18. Statistics" << endl;
            cout << "19. Treatment History" << endl;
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
            else if (choice == 13) {
                int patient = atoi(askLine("Patient ID: ").c_str());
                int doctor = atoi(askLine("Doctor ID (101 to 107): ").c_str());
                string date = askLine("Date (YYYY-MM-DD): ");
                string slot = askLine("Time slot (09:00, 10:00, 11:00, 14:00, 15:00): ");
                bookAppointment(patient, doctor, date, slot, message);
                cout << message << endl;
            }
            else if (choice == 14) {
                cancelAppointment(atoi(askLine("Appointment ID: ").c_str()), message);
                cout << message << endl;
            }
            else if (choice == 15) {
                showAppointments();
            }
            else if (choice == 16) {
                string name = askLine("Patient name: ");
                string extra = "";
                findByName(name, message, extra);
                cout << message << endl;
                cout << extra;
            }
            else if (choice == 17) {
                int low = atoi(askLine("From ID: ").c_str());
                int high = atoi(askLine("To ID: ").c_str());
                if (low > high) {
                    cout << "The first ID must be smaller than the second." << endl;
                }
                else {
                    cout << "Patient IDs: " << patientTree.rangeString(low, high) << endl;
                }
            }
            else if (choice == 18) {
                showStatistics();
            }
            else if (choice == 19) {
                showHistory();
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
        askLine("Press Enter to continue...");

        cout << "\nStep 9: Appointments, name search, ID range, statistics and history." << endl;
        bookAppointment(1002, 101, "2026-12-10", "10:00", message);
        cout << message << endl;
        bookAppointment(1003, 101, "2026-12-10", "10:00", message);
        cout << message << "  (the double-booking check stops this)" << endl;
        string extra = "";
        findByName("Ali Raza", message, extra);
        cout << message << endl << extra;
        cout << "IDs from 1001 to 1006: " << patientTree.rangeString(1001, 1006) << endl;
        showStatistics();
        showHistory();

        cout << "\nDemo complete. Choose 1 in the main menu to open the web dashboard." << endl;
    }
};