#include "db_connection.h"
#include <iostream>
#include <cppconn/driver.h>
#include <cppconn/exception.h>

using namespace std;
using namespace sql;

Connection* connectDatabase() {
    try {
        sql::Driver* driver = get_driver_instance();

        // Force TCP, disable SSL
        Connection* con = driver->connect("tcp://127.0.0.1:3307?sslMode=DISABLED", "root", "");
        con->setSchema("clinic_management");

        //cout << "Database connected successfully!\n";
        return con;
    }
    catch (sql::SQLException& e) {
        cerr << "Database connection failed: " << e.what() << endl;
        cerr << "Error code: " << e.getErrorCode() << ", SQLState: " << e.getSQLState() << endl;
        return nullptr;
    }
}
