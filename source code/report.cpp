#include "report.h"
#include <cppconn/statement.h>
#include <cppconn/resultset.h>
#include <ftxui/component/screen_interactive.hpp>
#include <ftxui/component/component.hpp>
#include <ftxui/component/component_base.hpp>
#include <ftxui/dom/elements.hpp>
#include <iomanip>
#include <sstream>

using namespace std;
using namespace ftxui;

// Utility: convert double to string with 2 decimals
string toFixed(double value) {
    ostringstream oss;
    oss << fixed << setprecision(2) << value;
    return oss.str();
}

string getMonthName(int month) {
    static const vector<string> months = {
        "January", "February", "March", "April", "May", "June",
        "July", "August", "September", "October", "November", "December"
    };
    if (month >= 1 && month <= 12)
        return months[month - 1];
    return "Unknown";
}


// ============================================================
// PATIENT SUMMARY (FTXUI table)
// ============================================================
void viewPatientSummary(sql::Connection* con) {
    system("cls");
    auto screen = ScreenInteractive::Fullscreen();
    vector<Element> rows;

    try {
        sql::Statement* stmt = con->createStatement();
        sql::ResultSet* res = stmt->executeQuery(
            "SELECT COUNT(*) AS total, "
            "SUM(CASE WHEN patient_type='Local' THEN 1 ELSE 0 END) AS local_count, "
            "SUM(CASE WHEN patient_type='Non-Local' THEN 1 ELSE 0 END) AS nonlocal_count "
            "FROM patients"
        );

        if (res->next()) {
            rows.push_back(hbox({
                text("Total Patients: ") | bold | color(Color::Cyan),
                text(to_string(res->getInt("total")))
                }));
            rows.push_back(hbox({
                text("Local Patients: ") | bold | color(Color::Green),
                text(to_string(res->getInt("local_count")))
                }));
            rows.push_back(hbox({
                text("Non-Local Patients: ") | bold | color(Color::Yellow),
                text(to_string(res->getInt("nonlocal_count")))
                }));
        }

        delete res;
        delete stmt;
    }
    catch (sql::SQLException& e) {
        rows.push_back(text("❌ SQL Error: " + string(e.what())) | color(Color::Red));
    }

    auto layout = Renderer([&] {
        return vbox({
            text("👥 PATIENT SUMMARY (YEARLY)") | bold | color(Color::Cyan) | center,
            separator(),
            vbox(rows) | borderRounded | center,
            separator(),
            text("Press ESC to exit") | dim | center
            }) | border | center;
        });

    auto ui = CatchEvent(layout, [&](Event e) {
        if (e == Event::Escape) { screen.ExitLoopClosure()(); return true; }
        return false;
        });

    screen.Loop(ui);
}

// ============================================================
// APPOINTMENT REPORT
// ============================================================
void viewAppointmentReport(sql::Connection* con) {
    system("cls");
    auto screen = ScreenInteractive::Fullscreen();
    vector<Element> rows;

    try {
        sql::Statement* stmt = con->createStatement();
        sql::ResultSet* res = stmt->executeQuery(
            "SELECT MONTH(appointment_date) AS month, "
            "COUNT(*) AS total_appointments, "
            "SUM(CASE WHEN status='Waiting' THEN 1 ELSE 0 END) AS waiting_count, "
            "SUM(CASE WHEN status='Approved' THEN 1 ELSE 0 END) AS approved_count, "
            "SUM(CASE WHEN status='Completed' THEN 1 ELSE 0 END) AS completed_count, "
            "COUNT(DISTINCT doctor_id) AS total_doctors "
            "FROM appointments WHERE YEAR(appointment_date)=2025 "
            "GROUP BY MONTH(appointment_date) ORDER BY month"
        );

        // Header
        rows.push_back(hbox({
            text("Month") | bold | size(WIDTH, EQUAL, 10),
            text("Total") | bold | size(WIDTH, EQUAL, 10),
            text("Waiting") | bold | size(WIDTH, EQUAL, 10),
            text("Approved") | bold | size(WIDTH, EQUAL, 10),
            text("Completed") | bold | size(WIDTH, EQUAL, 10),
            text("Doctors") | bold | size(WIDTH, EQUAL, 10)
            }) | bgcolor(Color::Blue) | color(Color::White));

        while (res->next()) {
            rows.push_back(hbox({
                text(getMonthName(res->getInt("month"))) | size(WIDTH, EQUAL, 10),
                text(to_string(res->getInt("total_appointments"))) | size(WIDTH, EQUAL, 10),
                text(to_string(res->getInt("waiting_count"))) | size(WIDTH, EQUAL, 10),
                text(to_string(res->getInt("approved_count"))) | size(WIDTH, EQUAL, 10),
                text(to_string(res->getInt("completed_count"))) | size(WIDTH, EQUAL, 10),
                text(to_string(res->getInt("total_doctors"))) | size(WIDTH, EQUAL, 10)
                }) | border);
        }

        delete res;
        delete stmt;
    }
    catch (sql::SQLException& e) {
        rows.push_back(text("❌ SQL Error: " + string(e.what())) | color(Color::Red));
    }

    auto layout = Renderer([&] {
        return vbox({
            text("📅 MONTHLY APPOINTMENT REPORT (2025)") | bold | color(Color::Cyan) | center,
            separator(),
            vbox(rows) | borderRounded | center | flex,
            separator(),
            text("Press ESC to exit") | dim | center
            }) | border | center;
        });

    auto ui = CatchEvent(layout, [&](Event e) {
        if (e == Event::Escape) { screen.ExitLoopClosure()(); return true; }
        return false;
        });

    screen.Loop(ui);
}

// ============================================================
// REVENUE SUMMARY
// ============================================================
void viewRevenueSummary(sql::Connection* con) {
    system("cls");
    auto screen = ScreenInteractive::Fullscreen();
    vector<Element> rows;

    try {
        sql::Statement* stmt = con->createStatement();
        sql::ResultSet* res = stmt->executeQuery(
            "SELECT MONTH(created_at) AS month, "
            "ROUND(SUM(total_amount),2) AS total_revenue, "
            "ROUND(SUM(CASE WHEN p.patient_type='Local' THEN total_amount ELSE 0 END),2) AS local_revenue, "
            "ROUND(SUM(CASE WHEN p.patient_type='Non-Local' THEN total_amount ELSE 0 END),2) AS nonlocal_revenue, "
            "COUNT(bill_id) AS total_bills "
            "FROM billing b JOIN patients p ON b.patient_id=p.patient_id "
            "WHERE YEAR(created_at)=2025 "
            "GROUP BY MONTH(created_at) ORDER BY month"
        );

        // Header
        rows.push_back(hbox({
            text("Month") | bold | size(WIDTH, EQUAL, 12),
            text("Total (RM)") | bold | size(WIDTH, EQUAL, 12),
            text("Local (RM)") | bold | size(WIDTH, EQUAL, 12),
            text("NonLocal (RM)") | bold | size(WIDTH, EQUAL, 12),
            text("Bills") | bold | size(WIDTH, EQUAL, 8)
            }) | bgcolor(Color::Blue) | color(Color::White));

        while (res->next()) {
            rows.push_back(hbox({
                text(getMonthName(res->getInt("month"))) | size(WIDTH, EQUAL, 12),
                text(toFixed(res->getDouble("total_revenue"))) | size(WIDTH, EQUAL, 12),
                text(toFixed(res->getDouble("local_revenue"))) | size(WIDTH, EQUAL, 12),
                text(toFixed(res->getDouble("nonlocal_revenue"))) | size(WIDTH, EQUAL, 12),
                text(to_string(res->getInt("total_bills"))) | size(WIDTH, EQUAL, 8)
                }) | border);
        }

        delete res;
        delete stmt;
    }
    catch (sql::SQLException& e) {
        rows.push_back(text("❌ SQL Error: " + string(e.what())) | color(Color::Red));
    }

    auto layout = Renderer([&] {
        return vbox({
            text("💰 MONTHLY REVENUE SUMMARY (2025)") | bold | color(Color::Cyan) | center,
            separator(),
            vbox(rows) | borderRounded | center | flex,
            separator(),
            text("Press ESC to exit") | dim | center
            }) | border | center;
        });

    auto ui = CatchEvent(layout, [&](Event e) {
        if (e == Event::Escape) { screen.ExitLoopClosure()(); return true; }
        return false;
        });

    screen.Loop(ui);
}

// ============================================================
// MEDICINE STOCK REPORT
// ============================================================
void viewMedicineReport(sql::Connection* con) {
    system("cls");
    auto screen = ScreenInteractive::Fullscreen();
    vector<Element> rows;

    try {
        sql::Statement* stmt = con->createStatement();
        sql::ResultSet* res = stmt->executeQuery(
            "SELECT m.medicine_id, m.name, m.stock, m.price, "
            "(SELECT COUNT(*) FROM medicine_log ml WHERE ml.medicine_id=m.medicine_id) AS updates, "
            "(SELECT MAX(updated_at) FROM medicine_log ml WHERE ml.medicine_id=m.medicine_id) AS last_update "
            "FROM medicines m ORDER BY m.name"
        );

        // Header
        rows.push_back(hbox({
            text("ID") | bold | size(WIDTH, EQUAL, 6),
            text("Name") | bold | size(WIDTH, EQUAL, 25),
            text("Stock") | bold | size(WIDTH, EQUAL, 8),
            text("Price (RM)") | bold | size(WIDTH, EQUAL, 10),
            text("Updates") | bold | size(WIDTH, EQUAL, 8),
            text("Last Updated") | bold | size(WIDTH, EQUAL, 22)
            }) | bgcolor(Color::Blue) | color(Color::White));

        while (res->next()) {
            rows.push_back(hbox({
                text(to_string(res->getInt("medicine_id"))) | size(WIDTH, EQUAL, 6),
                text(res->getString("name").asStdString()) | size(WIDTH, EQUAL, 25),
                text(to_string(res->getInt("stock"))) | size(WIDTH, EQUAL, 8),
                text(toFixed(res->getDouble("price"))) | size(WIDTH, EQUAL, 10),
                text(to_string(res->getInt("updates"))) | size(WIDTH, EQUAL, 8),
                text(res->getString("last_update").asStdString()) | size(WIDTH, EQUAL, 22)
                }) | border);
        }

        delete res;
        delete stmt;
    }
    catch (sql::SQLException& e) {
        rows.push_back(text("❌ SQL Error: " + string(e.what())) | color(Color::Red));
    }

    auto layout = Renderer([&] {
        return vbox({
            text("💊 MEDICINE STOCK REPORT (LIVE)") | bold | color(Color::Cyan) | center,
            separator(),
            vbox(rows) | borderRounded | center | flex,
            separator(),
            text("Press ESC to exit") | dim | center
            }) | border | center;
        });

    auto ui = CatchEvent(layout, [&](Event e) {
        if (e == Event::Escape) { screen.ExitLoopClosure()(); return true; }
        return false;
        });

    screen.Loop(ui);
}
