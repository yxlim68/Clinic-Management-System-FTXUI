#ifndef DOCTOR_H
#define DOCTOR_H

#include <cppconn/connection.h>

void addDoctor(sql::Connection* con);
void updateDoctor(sql::Connection* con);
void deleteDoctor(sql::Connection* con);
void viewDoctors(sql::Connection* con);
void searchDoctors(sql::Connection* con);
void updateDoctorPassword(sql::Connection* con, int user_id);

#endif
