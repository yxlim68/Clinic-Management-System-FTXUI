#include "billing.h"
#include "appointment.h"
#include "formatting/input_validation.h"
#include <cppconn/prepared_statement.h>
#include <cppconn/resultset.h>
#include <iostream>
#include <iomanip>
using namespace std;

#include <ftxui/component/component.hpp>
#include <ftxui/component/screen_interactive.hpp>
#include <ftxui/dom/elements.hpp>
using namespace ftxui;

void viewBilling(sql::Connection* con) {
    system("cls");
    auto screen = ftxui::ScreenInteractive::TerminalOutput();
    vector<vector<string>> rows;

    try {
        sql::Statement* stmt = con->createStatement();
        sql::ResultSet* res = stmt->executeQuery(
            "SELECT b.bill_id, b.appointment_id, b.total_amount, b.payment_status, b.created_at, "
            "p.name AS patient_name, d.name AS doctor_name, s.name AS staff_name "
            "FROM billing b "
            "JOIN appointments a ON b.appointment_id = a.appointment_id "
            "JOIN patients p ON a.patient_id = p.patient_id "
            "JOIN doctors d ON a.doctor_id = d.doctor_id "
            "LEFT JOIN staffs s ON b.updated_by = s.staff_id "
            "ORDER BY b.created_at DESC"
        );

        // Table header
        rows.push_back({ "Bill ID", "Appt ID", "Patient", "Doctor", "Created By", "Total (RM)", "Status", "Created At" });

        while (res->next()) {
            rows.push_back({
                to_string(res->getInt("bill_id")),
                to_string(res->getInt("appointment_id")),
                res->getString("patient_name").asStdString(),
                res->getString("doctor_name").asStdString(),
                res->getString("staff_name").asStdString(),
                to_string(res->getDouble("total_amount")),
                res->getString("payment_status").asStdString(),
                res->getString("created_at").asStdString()
                });
        }

        delete res;
        delete stmt;
    }
    catch (sql::SQLException& e) {
        showMessage("❌ Database Error", e.what(), ftxui::Color::Red);
        return;
    }

    if (rows.size() <= 1) {
        showMessage("ℹ️ Info", "No billing records found.", ftxui::Color::Yellow);
        return;
    }

    ftxui::Elements table_elements;
    for (size_t i = 0; i < rows.size(); ++i) {
        ftxui::Elements cols;
        vector<int> col_widths = { 8, 8, 18, 18, 18, 12, 12, 22 };
        for (size_t j = 0; j < rows[i].size(); ++j) {
            cols.push_back(ftxui::text(rows[i][j]) | ftxui::center | ftxui::size(ftxui::WIDTH, ftxui::EQUAL, col_widths[j]));
        }

        auto row_box = ftxui::hbox(std::move(cols)) | ftxui::border;
        if (i == 0) row_box = row_box | ftxui::bgcolor(ftxui::Color::Blue) | ftxui::color(ftxui::Color::White) | ftxui::bold;
        table_elements.push_back(row_box);
    }

    auto table_box = ftxui::vbox(std::move(table_elements));

    auto renderer = ftxui::Renderer([&] {
        return ftxui::vbox({
            ftxui::text("💳 BILLING LIST") | ftxui::bold | ftxui::color(ftxui::Color::Cyan) | ftxui::center,
            ftxui::separator(),
            table_box | ftxui::frame | ftxui::borderRounded,
            ftxui::separator(),
            ftxui::text("Press ESC or ENTER to continue") | ftxui::dim | ftxui::center
            }) | ftxui::center;
        });

    auto interactive = ftxui::CatchEvent(renderer, [&](ftxui::Event e) {
        if (e == ftxui::Event::Escape || e == ftxui::Event::Return) {
            screen.ExitLoopClosure()();
            return true;
        }
        return false;
        });

    screen.Loop(interactive);
}


void createBilling(sql::Connection* con, int staffID) {
    system("cls");
    viewAllAppointments(con);
    auto screen = ftxui::ScreenInteractive::Fullscreen();

    string apptID_str;
    bool confirmed = false;
    bool cancelled = false;
    double total = 0.0;
    string summaryText;

    auto input = Input(&apptID_str, "Enter Appointment ID");

    auto confirm_btn = Button("🧾 Create Bill", [&] {
        if (apptID_str.empty()) return;
        confirmed = true;
        screen.ExitLoopClosure()();
        });

    auto cancel_btn = Button("❌ Cancel", [&] {
        cancelled = true;
        screen.ExitLoopClosure()();
        });

    auto layout = Container::Vertical({
        input,
        Container::Horizontal({ confirm_btn, cancel_btn }),
        });

    auto renderer = Renderer(layout, [&] {
        return vbox({
            text("💳 CREATE BILL") | bold | color(Color::Cyan) | center,
            separator(),
            hbox(text("Appointment ID: "), input->Render()) | center,
            separator(),
            hbox(confirm_btn->Render(), text("   "), cancel_btn->Render()) | center,
            separator(),
            text("Press ESC or Cancel to go back") | dim | center
            }) | borderRounded | center;
        });

    auto ui = CatchEvent(renderer, [&](Event e) {
        if (e == Event::Escape) {
            cancelled = true;
            screen.ExitLoopClosure()();
            return true;
        }
        return false;
        });

    screen.Loop(ui);

    if (cancelled || !confirmed) return;

    int apptID = stoi(apptID_str);

    try {
        // ✅ Step 0: Check if bill already exists
        sql::PreparedStatement* checkStmt = con->prepareStatement(
            "SELECT bill_id FROM billing WHERE appointment_id=?"
        );
        checkStmt->setInt(1, apptID);
        sql::ResultSet* checkRes = checkStmt->executeQuery();
        if (checkRes->next()) {
            showMessage("⚠️ Billing Exists",
                "A bill already exists for this appointment!",
                Color::Yellow);
            delete checkRes;
            delete checkStmt;
            return;
        }
        delete checkRes;
        delete checkStmt;

        // Step 1: Get appointment + patient details
        sql::PreparedStatement* pstmt = con->prepareStatement(
            "SELECT a.appointment_id, p.patient_id, p.patient_type "
            "FROM appointments a "
            "JOIN patients p ON a.patient_id = p.patient_id "
            "WHERE a.appointment_id=?"
        );
        pstmt->setInt(1, apptID);
        sql::ResultSet* res = pstmt->executeQuery();

        if (!res->next()) {
            showMessage("❌ Error", "Appointment not found!", Color::Red);
            delete res;
            delete pstmt;
            return;
        }

        int patientID = res->getInt("patient_id");
        string patientType = res->getString("patient_type").asStdString();
        delete res;
        delete pstmt;

        // Step 2: Calculate medicine cost
        double medicineCost = 0.0;
        sql::PreparedStatement* costStmt = con->prepareStatement(
            "SELECT m.price, pr.quantity FROM prescriptions pr "
            "JOIN medicines m ON pr.medicine_id = m.medicine_id "
            "WHERE pr.appointment_id = ?"
        );
        costStmt->setInt(1, apptID);
        sql::ResultSet* costRes = costStmt->executeQuery();
        while (costRes->next()) {
            medicineCost += costRes->getDouble("price") * costRes->getInt("quantity");
        }
        delete costRes;
        delete costStmt;

        const double BASE_FEE = 30.0;
        double subtotal = BASE_FEE + medicineCost;
        double sst = (patientType == "Non-Local" || patientType == "non-local") ? subtotal * 0.06 : 0.0;
        total = subtotal + sst;

        // Step 3: Insert billing record
        pstmt = con->prepareStatement(
            "INSERT INTO billing (appointment_id, patient_id, total_amount, payment_status, created_at, updated_by) "
            "VALUES (?, ?, ?, 'Pending', NOW(), ?)"
        );
        pstmt->setInt(1, apptID);
        pstmt->setInt(2, patientID);
        pstmt->setDouble(3, total);
        pstmt->setInt(4, staffID);
        pstmt->executeUpdate();
        delete pstmt;

        // Step 4: Display summary
        summaryText =
            "Consultation Fee: RM 30.00\n" +
            string("Medicine Total: RM ") + to_string(medicineCost) + "\n" +
            (sst > 0 ? "SST (6% Non-Local): RM " + to_string(sst) + "\n" : "") +
            "Total Due: RM " + to_string(total);

        showMessage("✅ Bill Created", summaryText, Color::Green);
    }
    catch (sql::SQLException& e) {
        showMessage("❌ Database Error", e.what(), Color::Red);
    }
}


void updateBillingStatus(sql::Connection* con, int userID) {
    system("cls");
	viewBilling(con);
    using namespace ftxui;
    auto screen = ScreenInteractive::Fullscreen();

    std::string billID_str;
    bool confirmed = false;
    bool cancelled = false;
    std::string newStatus;
    std::string currentStatus;
    double totalAmount = 0.0;
    bool billFound = false;

    auto bill_input = Input(&billID_str, "Enter Bill ID");

    auto check_btn = Button("🔍 Check Bill", [&] {
        if (billID_str.empty()) return;
        try {
            sql::PreparedStatement* pstmt = con->prepareStatement(
                "SELECT payment_status, total_amount FROM billing WHERE bill_id=?"
            );
            pstmt->setInt(1, stoi(billID_str));
            sql::ResultSet* res = pstmt->executeQuery();

            if (res->next()) {
                billFound = true;
                currentStatus = res->getString("payment_status").asStdString();
                totalAmount = res->getDouble("total_amount");
            }
            else {
                showMessage("⚠️ Warning", "Bill not found!", Color::Yellow);
            }

            delete res;
            delete pstmt;
        }
        catch (sql::SQLException& e) {
            showMessage("❌ Error", e.what(), Color::Red);
        }
        });

    auto paid_btn = Button("💵 Mark as Paid", [&] {
        newStatus = "Paid";
        confirmed = true;
        screen.ExitLoopClosure()();
        });

    auto cancel_bill_btn = Button("🚫 Cancel Bill", [&] {
        newStatus = "Cancelled";
        confirmed = true;
        screen.ExitLoopClosure()();
        });

    auto back_btn = Button("🔙 Back", [&] {
        cancelled = true;
        screen.ExitLoopClosure()();
        });

    auto layout = Container::Vertical({
        bill_input,
        Container::Horizontal({ check_btn, back_btn }),
        Container::Horizontal({ paid_btn, cancel_bill_btn }),
        });

    auto renderer = Renderer(layout, [&] {
        Elements info;
        info.push_back(text("💰 UPDATE BILL PAYMENT STATUS") | bold | color(Color::Cyan) | center);
        info.push_back(separator());
        info.push_back(hbox(text("Bill ID: "), bill_input->Render()) | center);
        info.push_back(separator());
        info.push_back(hbox(check_btn->Render(), text("   "), back_btn->Render()) | center);

        if (billFound) {
            info.push_back(separator());
            info.push_back(text("Current Status: " + currentStatus) | center);
            info.push_back(text("Total Amount: RM " + to_string(totalAmount)) | center);

            if (currentStatus == "Paid" || currentStatus == "Cancelled") {
                info.push_back(separator());
                info.push_back(text("⚠️ This bill is already finalized (" + currentStatus + ").")
                    | color(Color::Yellow) | center);
            }
            else {
                info.push_back(separator());
                info.push_back(hbox(paid_btn->Render(), text("   "), cancel_bill_btn->Render()) | center);
            }
        }

        info.push_back(separator());
        info.push_back(text("Press ESC or Back to return") | dim | center);

        return vbox(info) | borderRounded | center;
        });

    auto ui = CatchEvent(renderer, [&](Event e) {
        if (e == Event::Escape) {
            cancelled = true;
            screen.ExitLoopClosure()();
            return true;
        }
        return false;
        });

    screen.Loop(ui);

    if (cancelled || !confirmed || billID_str.empty()) return;

    // 🚫 Don't allow update if already Paid or Cancelled
    if (currentStatus == "Paid" || currentStatus == "Cancelled") {
        showMessage("⚠️ Not Allowed", "This bill has already been finalized!", Color::Yellow);
        return;
    }

    int billID = stoi(billID_str);
    try {
        sql::PreparedStatement* pstmt = con->prepareStatement(
            "UPDATE billing SET payment_status=?, updated_by=?, updated_at=NOW() WHERE bill_id=?"
        );
        pstmt->setString(1, newStatus);
        pstmt->setInt(2, userID);
        pstmt->setInt(3, billID);
        int rows = pstmt->executeUpdate();
        delete pstmt;

        if (rows > 0)
            showMessage("✅ Success", "Payment status updated to " + newStatus, Color::Green);
        else
            showMessage("⚠️ Warning", "Bill not found!", Color::Yellow);
    }
    catch (sql::SQLException& e) {
        showMessage("❌ Error", e.what(), Color::Red);
    }
}

void searchBilling(sql::Connection* con) {
	system("cls");
    auto screen = ScreenInteractive::TerminalOutput();

    vector<vector<string>> all_rows;
    vector<vector<string>> rows;

    string search_query;
    auto search_input = Input(&search_query, "Search Bill / Patient / Doctor / Status");

    try {
        sql::Statement* stmt = con->createStatement();
        sql::ResultSet* res = stmt->executeQuery(
            "SELECT b.bill_id, b.appointment_id, p.name AS patient, d.name AS doctor, "
            "IFNULL(s.name,'-') AS staff, b.total_amount, b.payment_status, b.created_at "
            "FROM billing b "
            "JOIN appointments a ON b.appointment_id = a.appointment_id "
            "JOIN patients p ON a.patient_id = p.patient_id "
            "JOIN doctors d ON a.doctor_id = d.doctor_id "
            "LEFT JOIN staffs s ON b.updated_by = s.staff_id "
            "ORDER BY b.created_at DESC"
        );

        // Header
        all_rows.push_back({
            "Bill ID", "Appt ID", "Patient", "Doctor",
            "Created By", "Total (RM)", "Status", "Created At"
            });

        while (res->next()) {
            all_rows.push_back({
                to_string(res->getInt("bill_id")),
                to_string(res->getInt("appointment_id")),
                res->getString("patient").asStdString(),
                res->getString("doctor").asStdString(),
                res->getString("staff").asStdString(),
                to_string(res->getDouble("total_amount")),
                res->getString("payment_status").asStdString(),
                res->getString("created_at").asStdString()
                });
        }

        delete res;
        delete stmt;
    }
    catch (sql::SQLException& e) {
        showMessage("❌ Database Error", e.what(), Color::Red);
        return;
    }

    if (all_rows.size() <= 1) {
        showMessage("ℹ️ Info", "No billing records found.", Color::Yellow);
        return;
    }

    vector<int> col_widths = { 8, 8, 18, 18, 18, 12, 12, 22 };

    auto renderer = Renderer(search_input, [&] {
        rows.clear();
        rows.push_back(all_rows[0]); // header

        // Live filtering
        for (size_t i = 1; i < all_rows.size(); ++i) {
            const auto& r = all_rows[i];

            if (search_query.empty() ||
                r[0].find(search_query) != string::npos || // Bill ID
                r[1].find(search_query) != string::npos || // Appt ID
                r[2].find(search_query) != string::npos || // Patient
                r[3].find(search_query) != string::npos || // Doctor
                r[6].find(search_query) != string::npos) { // Status
                rows.push_back(r);
            }
        }

        Elements table_elements;
        for (size_t i = 0; i < rows.size(); ++i) {
            Elements cols;
            for (size_t j = 0; j < rows[i].size(); ++j) {
                cols.push_back(
                    text(rows[i][j])
                    | center
                    | size(WIDTH, EQUAL, col_widths[j])
                );
            }

            auto row_box = hbox(std::move(cols)) | border;
            if (i == 0)
                row_box = row_box
                | bgcolor(Color::Blue)
                | color(Color::White)
                | bold;

            table_elements.push_back(row_box);
        }

        auto table_box = vbox(std::move(table_elements));

        return vbox({
            text("💳 BILLING LIST")
                | bold
                | color(Color::Cyan)
                | center,
            separator(),
            hbox({
                text("🔍 "),
                search_input->Render()
            }) | border,
            separator(),
            table_box | frame | borderRounded,
            separator(),
            text("Type to search • ESC or ENTER to return")
                | dim
                | center
            }) | center;
        });

    auto ui = CatchEvent(renderer, [&](Event e) {
        if (e == Event::Escape || e == Event::Return) {
            screen.ExitLoopClosure()();
            return true;
        }
        return false;
        });

    screen.Loop(ui);
}

void deleteBilling(sql::Connection* con) {
	system("cls");
    searchBilling(con); // Display current billing list
    auto screen = ScreenInteractive::TerminalOutput();

    string bill_id_str;
    bool confirmed = false;

    // Step 1: Enter Bill ID
    auto id_input = Input(&bill_id_str, "Enter Bill ID to delete");

    auto fetch_btn = Button("🔍 Fetch Details", [&] {
        if (!bill_id_str.empty()) {
            confirmed = true;
            screen.ExitLoopClosure()();
        }
        });
    auto cancel_btn = Button("❌ Cancel", [&] { screen.ExitLoopClosure()(); });

    auto input_layout = Container::Vertical({
        id_input,
        Container::Horizontal({ fetch_btn, cancel_btn })
        });

    auto input_renderer = Renderer(input_layout, [&] {
        return vbox({
            text("💳 DELETE BILL") | bold | color(Color::Cyan) | center,
            separator(),
            hbox(text("Bill ID: "), id_input->Render()) | center,
            separator(),
            hbox(fetch_btn->Render(), text("   "), cancel_btn->Render()) | center
            }) | borderRounded | center;
        });

    screen.Loop(input_renderer);

    if (!confirmed) {
        showMessage("🟡 Cancelled", "Bill deletion cancelled.", Color::Yellow);
        return;
    }

    int billID = stoi(bill_id_str);
    string patientName, doctorName, paymentStatus;

    // Step 2: Fetch bill details
    try {
        sql::PreparedStatement* pstmt = con->prepareStatement(
            "SELECT p.name AS patient, d.name AS doctor, b.payment_status "
            "FROM billing b "
            "JOIN appointments a ON b.appointment_id = a.appointment_id "
            "JOIN patients p ON a.patient_id = p.patient_id "
            "JOIN doctors d ON a.doctor_id = d.doctor_id "
            "WHERE b.bill_id=?"
        );
        pstmt->setInt(1, billID);
        sql::ResultSet* res = pstmt->executeQuery();

        if (!res->next()) {
            showMessage("⚠️ Not Found", "No billing record found with that ID.", Color::Yellow);
            delete res;
            delete pstmt;
            return;
        }

        patientName = res->getString("patient").asStdString();
        doctorName = res->getString("doctor").asStdString();
        paymentStatus = res->getString("payment_status").asStdString();

        delete res;
        delete pstmt;
    }
    catch (sql::SQLException& e) {
        showMessage("❌ Error", e.what(), Color::Red);
        return;
    }

    // Step 3: Prevent deletion if paid
    if (paymentStatus == "Paid") {
        showMessage("❌ Action Denied", "Cannot delete a PAID bill.", Color::Red);
        return;
    }

    // Step 4: Confirmation screen
    bool deleteConfirmed = false;
    auto yes_btn = Button("✅ Yes, Delete", [&] {
        deleteConfirmed = true;
        screen.ExitLoopClosure()();
        });
    auto no_btn = Button("❌ Cancel", [&] {
        screen.ExitLoopClosure()();
        });

    auto confirm_layout = Container::Horizontal({ yes_btn, no_btn });

    auto confirm_renderer = Renderer(confirm_layout, [&] {
        return vbox({
            text("⚠️ CONFIRM DELETE") | bold | color(Color::Red) | center,
            separator(),
            text("You are about to delete bill:") | center,
            text("Patient: " + patientName) | bold | center,
            text("Doctor: " + doctorName) | bold | center,
            separator(),
            hbox(yes_btn->Render(), text("   "), no_btn->Render()) | center,
            separator(),
            text("Press ESC to cancel") | dim | center
            }) | borderRounded | center;
        });

    auto ui = CatchEvent(confirm_renderer, [&](Event e) {
        if (e == Event::Escape) {
            screen.ExitLoopClosure()();
            return true;
        }
        return false;
        });

    screen.Loop(ui);

    if (!deleteConfirmed) {
        showMessage("🟡 Cancelled", "Bill deletion cancelled.", Color::Yellow);
        return;
    }

    // Step 5: Delete bill
    try {
        sql::PreparedStatement* delStmt = con->prepareStatement(
            "DELETE FROM billing WHERE bill_id=?"
        );
        delStmt->setInt(1, billID);
        int rows = delStmt->executeUpdate();
        delete delStmt;

        if (rows > 0)
            showMessage("✅ Success", "Bill deleted successfully!", Color::Green);
        else
            showMessage("⚠️ Warning", "No bill found!", Color::Yellow);
    }
    catch (sql::SQLException& e) {
        showMessage("❌ Error", e.what(), Color::Red);
    }
}
