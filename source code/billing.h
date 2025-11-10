#ifndef BILLING_H
#define BILLING_H

#include <cppconn/connection.h>

void createBilling(sql::Connection* con, int staffID);
void viewBilling(sql::Connection* con);
void updateBillingStatus(sql::Connection* con, int staffID);

#endif
