#ifndef PATIENT_H
#define PATIENT_H

#include <cppconn/connection.h>

void patientManagementMenu(sql::Connection* con, int staffID);
void addPatient(sql::Connection* con, int staffID);
void updatePatient(sql::Connection* con, int staffID);
void viewPatients(sql::Connection* con);
void deletePatient(sql::Connection* con, int staffID);

#endif
