#include "report.h"
#include <cppconn/statement.h>
#include <cppconn/resultset.h>
#include <ftxui/component/screen_interactive.hpp>
#include <ftxui/component/component.hpp>
#include <ftxui/component/component_base.hpp>
#include <ftxui/dom/elements.hpp>
#include <ftxui/dom/node.hpp>
#include <iomanip>
#include <sstream>
#include <algorithm> 
#include <cmath>

using namespace std;
using namespace ftxui;

// ========================
// Utility functions
// ========================
string toFixed(double value) {
    ostringstream oss;
    oss << fixed << setprecision(2) << value;
    return oss.str();
}

string getMonthName(int month) {
    static const vector<string> months = {
        "Jan", "Feb", "Mar", "Apr", "May", "Jun",
        "Jul", "Aug", "Sep", "Oct", "Nov", "Dec"
    };
    if (month >= 1 && month <= 12)
        return months[month - 1];
    return "Unknown";
}

// ========================
// Year Selection Menu
// ========================
int selectYearForReport() {
    system("cls");
    auto screen = ScreenInteractive::Fullscreen();
    vector<int> years = { 2025, 2026 };
    int selected = 0;

    auto buttons = Container::Vertical({});
    for (int i = 0; i < years.size(); ++i) {
        buttons->Add(Button(to_string(years[i]), [&, i] {
            selected = i;
            screen.ExitLoopClosure()();
            }));
    }

    auto layout = Renderer(buttons, [&] {
        return vbox({
            text("📅 Select Year for Report") | bold | center,
            separator(),
            buttons->Render() | center,
            separator(),
            text("Use ↑ ↓ arrows and Enter to select") | dim | center
            }) | border | center;
        });

    screen.Loop(layout);
    return years[selected];
    system("cls");
}

// ========================
// Patient Summary
// ========================
void viewPatientSummary(sql::Connection* con) {
    system("cls");
    auto screen = ScreenInteractive::Fullscreen();
    vector<Element> rows;

    try {
        sql::Statement* stmt = con->createStatement();
        string query =
            "SELECT COUNT(*) AS total, "
            "SUM(CASE WHEN patient_type='Local' THEN 1 ELSE 0 END) AS local_count, "
            "SUM(CASE WHEN patient_type='Non-Local' THEN 1 ELSE 0 END) AS nonlocal_count "
            "FROM patients ";

        sql::ResultSet* res = stmt->executeQuery(query);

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
            text("👥 PATIENT SUMMARY") | bold | color(Color::Cyan) | center,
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

// ========================
// Appointment Report
// ========================
void viewAppointmentReport(sql::Connection* con) {
    int year = selectYearForReport(); // select year first
    auto screen = ScreenInteractive::Fullscreen();

    vector<int> totals(12, 0);
    vector<string> months(12);
    for (int i = 0; i < 12; ++i) months[i] = getMonthName(i + 1);

    int max_appointments = 0;

    try {
        sql::Statement* stmt = con->createStatement();
        string query =
            "SELECT MONTH(appointment_date) m, COUNT(*) c "
            "FROM appointments "
            "WHERE YEAR(appointment_date) = " + to_string(year) + " "
            "GROUP BY m ORDER BY m";

        sql::ResultSet* res = stmt->executeQuery(query);

        while (res->next()) {
            int m = res->getInt("m");
            int c = res->getInt("c");
            totals[m - 1] = c;
            max_appointments = max(max_appointments, c);
        }

        delete res;
        delete stmt;
    }
    catch (sql::SQLException& e) {
        cout << "SQL Error: " << e.what() << endl;
        return;
    }

    int peak_index = max_element(totals.begin(), totals.end()) - totals.begin();
    int graph_height = 15;
    int spacing = 10;
    int bar_width = 70 / 6;

    float scale = (max_appointments > 0) ? (float)graph_height / max_appointments : 1.0;

    Elements graph_rows;
    for (int h = graph_height; h > 0; --h) {
        Elements row;
        for (int i = 0; i < 12; ++i) {
            int bar_height = (int)(totals[i] * scale);
            if (totals[i] > 0 && bar_height == 0) bar_height = 1;

            Color bar_color;
            if (i == peak_index) bar_color = Color::Red;
            else if ((i + 1) % 2 == 0) bar_color = Color::Blue;
            else bar_color = Color::Green;

            if (bar_height >= h)
                row.push_back(text("█") | color(bar_color));
            else
                row.push_back(text(" "));

            row.push_back(text(string(spacing, ' ')));
        }
        graph_rows.push_back(hbox(row));
    }

    Elements month_labels;
    for (int i = 0; i < 12; ++i)
        month_labels.push_back(text(months[i]) | size(WIDTH, EQUAL, bar_width) | center);

    Elements month_rows;
    for (int i = 0; i < 12; ++i) {
        Color row_color;
        if (i == peak_index) row_color = Color::Red;
        else if ((i + 1) % 2 == 0) row_color = Color::Blue;
        else row_color = Color::Green;

        int table_bar_width = (max_appointments > 0) ? totals[i] * 50 / max_appointments : 0;
        if (totals[i] > 0 && table_bar_width == 0) table_bar_width = 1;

        month_rows.push_back(
            hbox({
                text(months[i]) | size(WIDTH, EQUAL, 8),
                text(string(table_bar_width, '#')) | color(row_color),
                filler(),
                text(to_string(totals[i]) + " appts") | color(row_color)
                })
        );
    }

    Element report_content = vbox({
        text("TOTAL APPOINTMENTS PER MONTH (" + to_string(year) + ")") | bold | color(Color::Cyan) | center,
        separator(),
        vbox(graph_rows) | borderRounded | center,
        hbox(month_labels) | center,
        separator(),
        text("MONTHLY BREAKDOWN") | bold | color(Color::Yellow) | center,
        vbox({ text(""), vbox(month_rows), text("") }) | border | flex,
        separator(),
        hbox({
            text("Peak Month: ") | bold,
            text(months[peak_index]) | color(Color::Red) | bold,
            text(" (" + to_string(totals[peak_index]) + " appointments)")
        }) | center
        }) | borderRounded | center | flex;

    auto ui = Renderer([&] {
        return vbox({
            text("APPOINTMENT REPORT") | bold | bgcolor(Color::Blue) | color(Color::White) | center,
            separator(),
            report_content | flex,
            separator(),
            text("Press ESC to exit") | dim | center
            }) | border | center | flex;
        });

    auto handler = CatchEvent(ui, [&](Event e) {
        if (e == Event::Escape) {
            screen.ExitLoopClosure()();
            return true;
        }
        return false;
        });

    screen.Loop(handler);
}

// ========================
// Revenue Summary
// ========================
void viewRevenueSummary(sql::Connection* con) {
    int year = selectYearForReport(); // select year first
    system("cls");
    auto screen = ScreenInteractive::Fullscreen();
    vector<Element> rows;

    try {
        sql::Statement* stmt = con->createStatement();
        string query =
            "SELECT m.month, "
            "IFNULL(ROUND(SUM(b.total_amount),2), 0) AS total_revenue, "
            "IFNULL(ROUND(SUM(CASE WHEN p.patient_type='Local' THEN b.total_amount ELSE 0 END),2), 0) AS local_revenue, "
            "IFNULL(ROUND(SUM(CASE WHEN p.patient_type='Non-Local' THEN b.total_amount ELSE 0 END),2), 0) AS nonlocal_revenue, "
            "IFNULL(COUNT(b.bill_id), 0) AS total_bills "
            "FROM ( "
            "   SELECT 1 AS month UNION ALL SELECT 2 UNION ALL SELECT 3 UNION ALL "
            "   SELECT 4 UNION ALL SELECT 5 UNION ALL SELECT 6 UNION ALL "
            "   SELECT 7 UNION ALL SELECT 8 UNION ALL SELECT 9 UNION ALL "
            "   SELECT 10 UNION ALL SELECT 11 UNION ALL SELECT 12 "
            ") m "
            "LEFT JOIN billing b "
            "   ON MONTH(b.created_at) = m.month "
            "   AND YEAR(b.created_at) = " + to_string(year) + " "
            "   AND b.payment_status = 'Paid' "
            "LEFT JOIN patients p ON b.patient_id = p.patient_id "
            "GROUP BY m.month "
            "ORDER BY m.month";

        sql::ResultSet* res = stmt->executeQuery(query);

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
            text("💰 MONTHLY REVENUE SUMMARY (" + to_string(year) + ")") | bold | color(Color::Cyan) | center,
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

// ========================
// Medicine Stock Report
// ========================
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

// ========================
// Reports Main Menu
// ========================
void showReportsMenu(sql::Connection* con) {
    auto screen = ScreenInteractive::Fullscreen();

    auto menu = Container::Vertical({
        Button("Patient Summary", [&] { viewPatientSummary(con); }),
        Button("Appointment Report", [&] { viewAppointmentReport(con); }),
        Button("Revenue Summary", [&] { viewRevenueSummary(con); }),
        Button("Medicine Stock Report", [&] { viewMedicineReport(con); }),
        Button("Exit", [&] { screen.ExitLoopClosure()(); })
        });

    auto layout = Renderer(menu, [&] {
        return vbox({
            text("📊 REPORTS MENU") | bold | center,
            separator(),
            menu->Render() | center,
            separator(),
            text("Use ↑ ↓ arrows and Enter to select") | dim | center
            }) | border | center;
        });

    screen.Loop(layout);
}
