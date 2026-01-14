#ifndef APPOINTMENT_H
#define APPOINTMENT_H

#include <cppconn/connection.h>
#include <string>
using namespace std;

// Structures
struct Appointment {
    int appointment_id;
    int patient_id;
    int doctor_id;
    string appointment_date;
    string status; // Waiting / Completed
    string diagnosis;
    string prescription;
};

// Staff Functions
void handlePatientAppointment(sql::Connection* con, int staffID);

// Doctor Functions
void viewAppointmentsAndManage(sql::Connection* con, int doctorID);

void viewAllAppointments(sql::Connection* con);
void deleteAppointment(sql::Connection* con);
#endif
