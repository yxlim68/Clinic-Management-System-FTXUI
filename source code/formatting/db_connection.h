#ifndef DB_CONNECT_H
#define DB_CONNECT_H

#include <cppconn/connection.h>

// Function declaration to connect to the MySQL database
sql::Connection* connectDatabase();

#endif
