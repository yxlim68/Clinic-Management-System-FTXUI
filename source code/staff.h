#ifndef STAFF_H
#define STAFF_H

#include <cppconn/connection.h>

void addStaff(sql::Connection* con);
void updateStaff(sql::Connection* con);
void deleteStaff(sql::Connection* con);
void viewStaffs(sql::Connection* con);
void searchStaffs(sql::Connection* con);
void updateStaffPassword(sql::Connection* con, int user_id);

#endif
