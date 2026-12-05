#pragma once
#include <iostream>
#include <string>
using namespace std;

struct AppointmentNode {
    int appointmentId;
    int patientId;
    int doctorId;
    string date;
    string slot;
    string status;          // "Booked" or "Cancelled"
    AppointmentNode* next;

    AppointmentNode(int id, int patient, int doctor, string appointmentDate, string appointmentSlot) {
        appointmentId = id;
        patientId = patient;
        doctorId = doctor;
        date = appointmentDate;
        slot = appointmentSlot;
        status = "Booked";
        next = NULL;
    }
};

class AppointmentList {
private:
    AppointmentNode* head;
    int nextId;

public:
    AppointmentList() {
        head = NULL;
        nextId = 1;
    }

    ~AppointmentList() {
        while (head != NULL) {
            AppointmentNode* nextnode = head->next;
            delete head;
            head = nextnode;
        }
    }

    AppointmentNode* first() {
        return head;
    }

    AppointmentNode* find(int id) {
        AppointmentNode* temp = head;
        while (temp != NULL) {
            if (temp->appointmentId == id) {
                return temp;
            }
            temp = temp->next;
        }
        return NULL;
    }

    // True if this doctor already has a booked appointment at that date and time
    bool isDoctorBusy(int doctorId, string date, string slot) {
        AppointmentNode* temp = head;
        while (temp != NULL) {
            if (temp->doctorId == doctorId && temp->date == date && temp->slot == slot && temp->status == "Booked") {
                return true;
            }
            temp = temp->next;
        }
        return false;
    }

    // Adds the appointment at the end of the list and returns its ID
    int add(int patientId, int doctorId, string date, string slot) {
        AppointmentNode* newnode = new AppointmentNode(nextId, patientId, doctorId, date, slot);
        nextId++;

        if (head == NULL) {
            head = newnode;
        }
        else {
            AppointmentNode* temp = head;
            while (temp->next != NULL) {
                temp = temp->next;
            }
            temp->next = newnode;
        }
        return newnode->appointmentId;
    }

    bool cancel(int id) {
        AppointmentNode* node = find(id);
        if (node == NULL || node->status != "Booked") {
            return false;
        }
        node->status = "Cancelled";
        return true;
    }

    void cancelForPatient(int patientId) {
        AppointmentNode* temp = head;
        while (temp != NULL) {
            if (temp->patientId == patientId && temp->status == "Booked") {
                temp->status = "Cancelled";
            }
            temp = temp->next;
        }
    }
};
