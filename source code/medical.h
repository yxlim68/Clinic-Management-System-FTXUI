#ifndef MEDICAL_H
#define MEDICAL_H

#include <cppconn/connection.h>

void viewApprovedPrescriptions(sql::Connection* con);
void addMedicine(sql::Connection* con);
void updateMedicine(sql::Connection* con, int userID);
void deleteMedicine(sql::Connection* con);
void viewMedicinesStock(sql::Connection* con);
void dispenseMedicine(sql::Connection* con);
void addMedicineStock(sql::Connection* con, int userID);
void viewMedicineLogs(sql::Connection* con);
void searchMedicinesStock(sql::Connection* con);

#endif
