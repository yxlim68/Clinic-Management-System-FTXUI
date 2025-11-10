// Clinic Management System.cpp : Defines the entry point for the application.
//

#include "Clinic Management System.h"

#include <iostream>
#include "source code/formatting/db_connection.h"
#include "source code/formatting/format_utils.h"
#include "source code/login.h"

using namespace std;
using namespace sql;

int main() {
    HWND console = GetConsoleWindow();
    ShowWindow(console, SW_MAXIMIZE); // Maximize console window

    printDivider('=');
    printCenteredLine("CLINIC MANAGEMENT SYSTEM");
    printDivider('=');

    Connection* con = connectDatabase();
    if (!con) return 1;

    while (true) {  // loop for login/logout
        UserSession currentUser;

        // LOGIN LOOP
        while (true) {
            currentUser = loginUser(con);
            if (!currentUser.role.empty()) break; // login success
            printCenteredLine("Login failed. Try again or type '0' as username to exit.\n");

            string testExit;
            printCenteredLine("Username: ");
            cin >> testExit;
            if (testExit == "0") {
                delete con;
                return 0; // exit program
            }
        }

        // ROLE-BASED MENU
        if (currentUser.role == "Admin") {
            showAdminMenu(con, currentUser);
        }
        else if (currentUser.role == "Doctor") {
            showDoctorMenu(con, currentUser);
        }
        else if (currentUser.role == "Staff") {
            showStaffMenu(con, currentUser);
        }

        // After menu returns (logout), loop goes back to login
        printCenteredLine("\nYou have logged out. Returning to login page...\n");
    }

    delete con;
    return 0;
}
