#ifndef BILLING_H
#define BILLING_H

#include <cppconn/connection.h>

void createBilling(sql::Connection* con, int staffID);
void viewBilling(sql::Connection* con);
void searchBilling(sql::Connection* con);
void deleteBilling(sql::Connection* con);
void updateBillingStatus(sql::Connection* con, int staffID);

#endif
