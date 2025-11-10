#ifndef REPORT_H
#define REPORT_H

#include <cppconn/connection.h>

void viewPatientSummary(sql::Connection* con);
void viewAppointmentReport(sql::Connection* con);
void viewRevenueSummary(sql::Connection* con);
void viewMedicineReport(sql::Connection* con);

#endif
