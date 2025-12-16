#include <iostream>
#include <windows.h>
#include <vector>
#include <string>
#include "login.h"
#include <cppconn/prepared_statement.h>
#include <cppconn/resultset.h>
#include <conio.h>
#include "patient.h"
#include "appointment.h"
#include "doctor.h"
#include "staff.h"
#include "medical.h"
#include "billing.h"
#include "report.h"
#include "formatting/format_utils.h"
#include "formatting/input_validation.h"
#include "formatting/db_connection.h"
// Include FTXUI
#include <ftxui/component/screen_interactive.hpp>
#include <ftxui/component/component.hpp>
#include <ftxui/dom/elements.hpp>

using namespace ftxui;
using namespace std;
using namespace sql;

// 🔹 Helper for submenu screens
int showFTXUIMenu(const std::string& title, const std::vector<std::string>& options) {
    int selected = 0;
    auto screen = ScreenInteractive::TerminalOutput();

    auto menu = Menu(&options, &selected);

    // ✅ Handle Enter key manually
    auto component = CatchEvent(menu, [&](const Event& event) {
        if (event == Event::Return) { // When user presses Enter
            screen.ExitLoopClosure()();      // Exit the screen loop
            return true;
        }
        return false;
        });

    auto renderer = Renderer(component, [&] {
        return vbox({
            text(title) | bold | center,
            separator(),
            menu->Render() | borderRounded | center,
            separator(),
            text("Use ↑↓ to move, ENTER to select") | dim | center,
            }) | border | center;
        });

    screen.Loop(renderer);
    return selected;
}

int main() {
    HWND console = GetConsoleWindow();
    ShowWindow(console, SW_MAXIMIZE);

    Connection* con = connectDatabase();
    if (!con) return 1;

    while (true) {
        // =======================================================
        // LOGIN SCREEN
        // =======================================================
        UserSession currentUser = loginUser(con);
        if (currentUser.role.empty()) {
            printCenteredLine("Login cancelled or failed.\n");
            continue;
        }

        // =======================================================
        // MAIN DASHBOARD MENU (NUMERIC)
        // =======================================================
        vector<string> menu_items;

        if (currentUser.role == "Admin")
            menu_items = {
                "1. Manage Patients",
                "2. Manage Staffs",
                "3. Manage Doctors",
                "4. Manage Appointments",
                "5. Manage Medicines & Stock",
                "6. View Billings",
                "7. View Reports",
                "8. Logout"
        };
        else if (currentUser.role == "Doctor")
            menu_items = {
                "1. Manage Patients",
                "2. View & Approve Appointments",
                "3. View Appointment History",
                "4. View Medicines & Stock",
                "5. Update Login Password",
                "6. Logout"
        };
        else if (currentUser.role == "Staff")
            menu_items = {
                "1. Register/Search Patient & Make Appointment",
                "2. Create Billing & Payments",
                "3. Update Billing & Payments",
                "4. Dispense Medicine (Approved Prescriptions)",
                "5. View/Add Medicine Stock",
                "6. Update Login Password",
                "7. Logout"
        };

        while (true) {
            int main_choice = showFTXUIMenu(
                "🏥 Clinic Management System \n" +
                currentUser.username + " (" + currentUser.role + ")",
                menu_items
            );

            string choice = menu_items[main_choice];

            // ========== ADMIN ==========
            if (currentUser.role == "Admin") {

                if (main_choice == 0) patientManagementMenu(con, currentUser.userID);

                else if (main_choice == 1) {
                    vector<string> staff_opts = {
                        "1. View Staffs",
                        "2. Add Staff",
                        "3. Update Staff",
                        "4. Delete Staff",
                        "5. Back"
                    };
                    while (true) {
                        int c = showFTXUIMenu("👩‍💼 Staff Management", staff_opts);
                        if (c == 0) viewStaffs(con);
                        else if (c == 1) addStaff(con);
                        else if (c == 2) updateStaff(con);
                        else if (c == 3) deleteStaff(con);
                        else {
                            system("cls");
                            break;
                        }
                    }
                }

                else if (main_choice == 2) {
                    vector<string> doc_opts = {
                        "1. View Doctors",
                        "2. Add Doctor",
                        "3. Update Doctor",
                        "4. Delete Doctor",
                        "5. Back"
                    };
                    while (true) {
                        int c = showFTXUIMenu("👨‍⚕️ Doctor Management", doc_opts);
                        if (c == 0) viewDoctors(con);
                        else if (c == 1) addDoctor(con);
                        else if (c == 2) updateDoctor(con);
                        else if (c == 3) deleteDoctor(con);
                        else {
                            system("cls");
                            break;
                        }
                    }
                }

                else if (main_choice == 3) viewAllAppointments(con);

                else if (main_choice == 4) {
                    vector<string> med_opts = {
                        "1. Add Medicine",
                        "2. Update Medicine",
                        "3. Delete Medicine",
                        "4. View Stock",
                        "5. Back"
                    };
                    while (true) {
                        int c = showFTXUIMenu("💊 Medicine Management", med_opts);
                        if (c == 0) addMedicine(con);
                        else if (c == 1) updateMedicine(con, currentUser.userID);
                        else if (c == 2) deleteMedicine(con);
                        else if (c == 3) viewMedicinesStock(con);
                        else {
                            system("cls");
                            break;
                        }
                    }
                }

                else if (main_choice == 5) viewBilling(con);

                else if (main_choice == 6) {
                    vector<string> rep_opts = {
                        "1. Patient Summary",
                        "2. Appointment Report",
                        "3. Revenue Summary",
                        "4. Medicine Stock Report",
                        "5. Back"
                    };
                    while (true) {
                        int c = showFTXUIMenu("📊 Reports", rep_opts);
                        if (c == 0) viewPatientSummary(con);
                        else if (c == 1) viewAppointmentReport(con);
                        else if (c == 2) viewRevenueSummary(con);
                        else if (c == 3) viewMedicineReport(con);
                        else {
                            system("cls");
                            break;
                        }
                    }
                }

                else if (main_choice == 7) break; // logout
            }

            // ========== DOCTOR ==========
            else if (currentUser.role == "Doctor") {
                if (main_choice == 0) patientManagementMenu(con, currentUser.userID);
                else if (main_choice == 1) viewAppointmentsAndManage(con, currentUser.userID);
                else if (main_choice == 2) viewAllAppointments(con);
                else if (main_choice == 3) viewMedicinesStock(con);
                else if (main_choice == 4) updateDoctorPassword(con, currentUser.userID);
                else if (main_choice == 5) { break; system("cls"); } // logout
            }

            // ========== STAFF ==========
            else if (currentUser.role == "Staff") {
                if (main_choice == 0) handlePatientAppointment(con, currentUser.userID);
                else if (main_choice == 1) createBilling(con, currentUser.userID);
                else if (main_choice == 2) updateBillingStatus(con, currentUser.userID);
                else if (main_choice == 3) viewApprovedPrescriptions(con);
                else if (main_choice == 4) addMedicineStock(con, currentUser.userID);
                else if (main_choice == 5) updateStaffPassword(con, currentUser.userID);
                else if (main_choice == 6) { break; system("cls");} // logout
            }
        }
    }

    system("cls");
    delete con;
    return 0;
}
