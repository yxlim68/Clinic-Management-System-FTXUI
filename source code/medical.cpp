#include "medical.h"
#include "formatting/input_validation.h"
#include <cppconn/prepared_statement.h>
#include <cppconn/resultset.h>
#include <iostream>
#include <iomanip>
#include <ftxui/component/screen_interactive.hpp>
#include <ftxui/component/component.hpp>
#include <ftxui/dom/elements.hpp>
#include <iostream>
#include <sstream>
#include <iomanip>
using namespace ftxui;
using namespace std;

// Staff views approved prescriptions to dispense
void viewMedicinesStock(sql::Connection* con) {
    system("cls");
    auto screen = ftxui::ScreenInteractive::TerminalOutput();
    vector<vector<string>> rows;

    try {
        sql::Statement* stmt = con->createStatement();
        sql::ResultSet* res = stmt->executeQuery(
            "SELECT medicine_id, name, stock, price FROM medicines ORDER BY medicine_id ASC"
        );

        // Table header
        rows.push_back({ "ID", "Name", "Stock", "Price (RM)" });

        while (res->next()) {
            rows.push_back({
                to_string(res->getInt("medicine_id")),
                res->getString("name").asStdString(),
                to_string(res->getInt("stock")),
                to_string(res->getDouble("price"))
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
        showMessage("ℹ️ Info", "No medicines found.", ftxui::Color::Yellow);
        return;
    }

    ftxui::Elements table_elements;
    for (size_t i = 0; i < rows.size(); ++i) {
        ftxui::Elements cols;
        for (const auto& col : rows[i]) {
            cols.push_back(ftxui::text(col) | ftxui::center | ftxui::size(ftxui::WIDTH, ftxui::EQUAL, 18));
        }

        auto row_box = ftxui::hbox(std::move(cols)) | ftxui::border;
        if (i == 0) row_box = row_box | ftxui::bgcolor(ftxui::Color::Blue) | ftxui::color(ftxui::Color::White) | ftxui::bold;
        table_elements.push_back(row_box);
    }

    auto table_box = ftxui::vbox(std::move(table_elements));

    auto renderer = ftxui::Renderer([&] {
        return ftxui::vbox({
            ftxui::text("💊 MEDICINE STOCK LIST") | ftxui::bold | ftxui::color(ftxui::Color::Cyan) | ftxui::center,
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

void searchMedicinesStock(sql::Connection* con) {
    system("cls");
    auto screen = ftxui::ScreenInteractive::TerminalOutput();

    vector<vector<string>> all_rows;   // full data
    vector<vector<string>> rows;       // filtered data

    string search_query;
    auto search_input = ftxui::Input(&search_query, "Search by ID or Name");

    try {
        sql::Statement* stmt = con->createStatement();
        sql::ResultSet* res = stmt->executeQuery(
            "SELECT medicine_id, name, stock, price FROM medicines ORDER BY medicine_id ASC"
        );

        // Header
        all_rows.push_back({ "ID", "Name", "Stock", "Price (RM)" });

        while (res->next()) {
            all_rows.push_back({
                to_string(res->getInt("medicine_id")),
                res->getString("name").asStdString(),
                to_string(res->getInt("stock")),
                to_string(res->getDouble("price"))
                });
        }

        delete res;
        delete stmt;
    }
    catch (sql::SQLException& e) {
        showMessage("❌ Database Error", e.what(), ftxui::Color::Red);
        return;
    }

    if (all_rows.size() <= 1) {
        showMessage("ℹ️ Info", "No medicines found.", ftxui::Color::Yellow);
        return;
    }

    auto renderer = ftxui::Renderer(search_input, [&] {
        rows.clear();
        rows.push_back(all_rows[0]); // header

        // Filter logic
        for (size_t i = 1; i < all_rows.size(); ++i) {
            const auto& row = all_rows[i];
            string id = row[0];
            string name = row[1];

            if (search_query.empty() ||
                id.find(search_query) != string::npos ||
                name.find(search_query) != string::npos) {
                rows.push_back(row);
            }
        }

        ftxui::Elements table_elements;
        for (size_t i = 0; i < rows.size(); ++i) {
            ftxui::Elements cols;
            for (const auto& col : rows[i]) {
                cols.push_back(
                    ftxui::text(col)
                    | ftxui::center
                    | ftxui::size(ftxui::WIDTH, ftxui::EQUAL, 18)
                );
            }

            auto row_box = ftxui::hbox(std::move(cols)) | ftxui::border;
            if (i == 0)
                row_box = row_box
                | ftxui::bgcolor(ftxui::Color::Blue)
                | ftxui::color(ftxui::Color::White)
                | ftxui::bold;

            table_elements.push_back(row_box);
        }

        auto table_box = ftxui::vbox(std::move(table_elements));

        return ftxui::vbox({
            ftxui::text("💊 MEDICINE STOCK LIST")
                | ftxui::bold
                | ftxui::color(ftxui::Color::Cyan)
                | ftxui::center,
            ftxui::separator(),
            ftxui::hbox({
                ftxui::text("🔍 "),
                search_input->Render()
            }) | ftxui::border,
            ftxui::separator(),
            table_box | ftxui::frame | ftxui::borderRounded,
            ftxui::separator(),
            ftxui::text("Type to search • ESC or ENTER to exit")
                | ftxui::dim
                | ftxui::center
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


void viewMedicineLog(sql::Connection* con) {
    system("cls");
    auto screen = ftxui::ScreenInteractive::TerminalOutput();
    vector<vector<string>> rows;

    try {
        sql::Statement* stmt = con->createStatement();
        sql::ResultSet* res = stmt->executeQuery(
            "SELECT ml.medicine_id, m.name, ml.change_qty, ml.action, ml.updated_at "
            "FROM medicine_log ml "
            "JOIN medicines m ON ml.medicine_id = m.medicine_id "
            "ORDER BY ml.updated_at DESC"
        );

        // Table header
        rows.push_back({
            "Medicine ID",
            "Medicine Name",
            "Qty Change",
            "Action",
            "Updated At"
            });

        while (res->next()) {
            rows.push_back({
                to_string(res->getInt("medicine_id")),
                res->getString("name").asStdString(),
                to_string(res->getInt("change_qty")),
                res->getString("action").asStdString(),
                res->getString("updated_at").asStdString()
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
        showMessage("ℹ️ Info", "No medicine log records found.", ftxui::Color::Yellow);
        return;
    }

    // Build table UI
    ftxui::Elements table_elements;
    for (size_t i = 0; i < rows.size(); ++i) {
        ftxui::Elements cols;

        for (const auto& col : rows[i]) {
            cols.push_back(
                ftxui::text(col)
                | ftxui::center
                | ftxui::size(ftxui::WIDTH, ftxui::EQUAL, 20)
            );
        }

        auto row_box = ftxui::hbox(std::move(cols)) | ftxui::border;

        // Header styling
        if (i == 0) {
            row_box = row_box
                | ftxui::bgcolor(ftxui::Color::Blue)
                | ftxui::color(ftxui::Color::White)
                | ftxui::bold;
        }

        table_elements.push_back(row_box);
    }

    auto table_box = ftxui::vbox(std::move(table_elements));

    auto renderer = ftxui::Renderer([&] {
        return ftxui::vbox({
            ftxui::text("📜 MEDICINE STOCK UPDATE LOG")
                | ftxui::bold
                | ftxui::color(ftxui::Color::Cyan)
                | ftxui::center,
            ftxui::separator(),
            table_box | ftxui::frame | ftxui::borderRounded,
            ftxui::separator(),
            ftxui::text("Press ESC or ENTER to continue")
                | ftxui::dim
                | ftxui::center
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


// Add new medicine (Admin only)
void addMedicine(sql::Connection* con) {
    system("cls");
    auto screen = ScreenInteractive::Fullscreen();

    std::string name;
    std::string stock_str;
    std::string price_str;

    bool submitted = false;

    // Inputs
    auto name_input = Input(&name, "Enter medicine name");
    auto stock_input = Input(&stock_str, "Enter stock quantity");
    auto price_input = Input(&price_str, "Enter price (RM)");

    // Buttons
    auto submit_btn = Button("💾 Save", [&] {
        if (name.empty() || stock_str.empty() || price_str.empty()) {
            showMessage("⚠️ Incomplete", "Please fill in all fields.", Color::Yellow);
            return;
        }
        submitted = true;
        screen.ExitLoopClosure()();
        });

    auto cancel_btn = Button("❌ Cancel", [&] {
        screen.ExitLoopClosure()();
        });

    auto container = Container::Vertical({
        name_input, stock_input, price_input,
        Container::Horizontal({ submit_btn, cancel_btn })
        });

    auto renderer = Renderer(container, [&] {
        return vbox({
            text("➕ ADD NEW MEDICINE") | bold | color(Color::Cyan) | center,
            separator(),
            hbox(text("Name:      "), name_input->Render()) | center,
            hbox(text("Stock:     "), stock_input->Render()) | center,
            hbox(text("Price (RM):"), price_input->Render()) | center,
            separator(),
            hbox({ submit_btn->Render(), text("   "), cancel_btn->Render() }) | center,
            separator(),
            text("Use TAB to move between fields. Press ENTER or click Save.") | dim | center
            }) | borderRounded | center | size(HEIGHT, LESS_THAN, 20);
        });

    auto ui = CatchEvent(renderer, [&](Event e) {
        if (e == Event::Escape) {
            screen.ExitLoopClosure()();
            return true;
        }
        return false;
        });

    screen.Loop(ui);

    if (!submitted) return;

    // After confirmation, insert to DB
    try {
        int stock = stoi(stock_str);
        double price = stod(price_str);

        sql::PreparedStatement* pstmt = con->prepareStatement(
            "INSERT INTO medicines (name, stock, price) VALUES (?, ?, ?)"
        );
        pstmt->setString(1, name);
        pstmt->setInt(2, stock);
        pstmt->setDouble(3, price);
        pstmt->executeUpdate();
        delete pstmt;

        showMessage("✅ Success", "Medicine added successfully!", Color::Green);
    }
    catch (std::exception& e) {
        showMessage("❌ Error", e.what(), Color::Red);
    }
}


// View medicines stock
void viewApprovedPrescriptions(sql::Connection* con) {
    system("cls");
    auto screen = ScreenInteractive::Fullscreen();

    std::vector<std::vector<std::string>> data;
    std::vector<std::string> headers = { "Appt ID", "Patient", "Doctor", "Prescription" };

    try {
        sql::Statement* stmt = con->createStatement();
        sql::ResultSet* res = stmt->executeQuery(
            "SELECT a.appointment_id, p.name AS patient_name, d.name AS doctor_name, "
            "GROUP_CONCAT(CONCAT(m.name, ' x', pr.quantity) SEPARATOR ', ') AS prescription_list "
            "FROM appointments a "
            "JOIN patients p ON a.patient_id = p.patient_id "
            "JOIN doctors d ON a.doctor_id = d.doctor_id "
            "LEFT JOIN prescriptions pr ON a.appointment_id = pr.appointment_id "
            "LEFT JOIN medicines m ON pr.medicine_id = m.medicine_id "
            "WHERE a.status='Completed' AND DATE(a.completed_at) = CURRENT_DATE "
            "GROUP BY a.appointment_id, p.name, d.name "
            "ORDER BY a.appointment_id DESC"
        );

        while (res->next()) {
            data.push_back({
                to_string(res->getInt("appointment_id")),
                res->getString("patient_name").asStdString(),
                res->getString("doctor_name").asStdString(),
                res->isNull("prescription_list") ? "-" : res->getString("prescription_list").asStdString()
                });
        }

        delete res;
        delete stmt;
    }
    catch (sql::SQLException& e) {
        showMessage("❌ Error", e.what(), Color::Red);
        return;
    }

    int selected = 0;
    auto table_entries = Container::Vertical({});
    for (auto& row : data) {
        std::string line = formatRow({
            {row[0], 10}, {row[1], 25}, {row[2], 25}, {row[3], 50}
            });
        table_entries->Add(Button(line, [] {}));
    }

    auto back_btn = Button("🔙 Back", [&] { screen.ExitLoopClosure()(); });

    auto layout = Container::Vertical({
        table_entries,
        back_btn
        });

    auto renderer = Renderer(layout, [&] {
        Elements rows;
        rows.push_back(text("💊 APPROVED PRESCRIPTIONS TODAY") | bold | color(Color::Green) | center);
        rows.push_back(separator());
        std::string header = formatRow({ {"Appt ID",10}, {"Patient",25}, {"Doctor",25}, {"Prescription",50} });
        rows.push_back(text(header) | bold | center);
        rows.push_back(separator());

        if (data.empty()) {
            rows.push_back(text("No approved prescriptions today.") | color(Color::Yellow) | center);
        }
        else {
            for (auto& row : data) {
                std::string line = formatRow({
                    {row[0],10}, {row[1],25}, {row[2],25}, {row[3],50}
                    });
                rows.push_back(text(line) | center);
            }
        }

        rows.push_back(separator());
        rows.push_back(hbox(back_btn->Render()) | center);

        return vbox(std::move(rows)) | borderRounded | center | size(HEIGHT, LESS_THAN, 40);
        });

    screen.Loop(renderer);
}


// Update medicine (Admin only)
void updateMedicine(sql::Connection* con, int userID) {
    system("cls");
    viewMedicinesStock(con); // Display current medicines
    auto screen = ftxui::ScreenInteractive::TerminalOutput();

    string id_str, name, stock_str, price_str;
    bool confirmed = false;

    // Step 1: Enter Medicine ID
    auto id_input = ftxui::Input(&id_str, "Enter Medicine ID to Update");

    auto fetch_btn = ftxui::Button("🔍 Fetch Details", [&] {
        if (!id_str.empty()) {
            confirmed = true;
            screen.ExitLoopClosure()();
        }
        });
    auto cancel_btn = ftxui::Button("❌ Cancel", [&] { screen.ExitLoopClosure()(); });

    auto id_layout = ftxui::Container::Vertical({
        id_input,
        ftxui::Container::Horizontal({ fetch_btn, cancel_btn })
        });

    auto id_renderer = ftxui::Renderer(id_layout, [&] {
        return ftxui::vbox({
            ftxui::text("✏️ UPDATE MEDICINE") | ftxui::bold | ftxui::color(ftxui::Color::Yellow) | ftxui::center,
            ftxui::separator(),
            ftxui::hbox(ftxui::text("Medicine ID: "), id_input->Render()) | ftxui::center,
            ftxui::separator(),
            ftxui::hbox(fetch_btn->Render(), ftxui::text("   "), cancel_btn->Render()) | ftxui::center
            }) | ftxui::borderRounded | ftxui::center;
        });

    screen.Loop(id_renderer);
    if (!confirmed) return;

    int medID = stoi(id_str);

    // Step 2: Fetch current medicine details
    try {
        sql::PreparedStatement* pstmt = con->prepareStatement(
            "SELECT name, stock, price FROM medicines WHERE medicine_id=?"
        );
        pstmt->setInt(1, medID);
        sql::ResultSet* res = pstmt->executeQuery();

        if (!res->next()) {
            showMessage("⚠️ Not Found", "No medicine found with this ID.", ftxui::Color::Yellow);
            delete res;
            delete pstmt;
            return;
        }

        name = res->getString("name").asStdString();
        stock_str = to_string(res->getInt("stock"));
        price_str = to_string(res->getDouble("price"));

        delete res;
        delete pstmt;
    }
    catch (sql::SQLException& e) {
        showMessage("❌ Error", e.what(), ftxui::Color::Red);
        return;
    }

    // Step 3: Update medicine fields
    bool updated = false;

    auto name_input = ftxui::Input(&name, "Name");
    auto stock_input = ftxui::Input(&stock_str, "Stock");
    auto price_input = ftxui::Input(&price_str, "Price (RM)");

    auto save_btn = ftxui::Button("💾 Save Changes", [&] {
        updated = true;
        screen.ExitLoopClosure()();
        });
    auto cancel2_btn = ftxui::Button("❌ Cancel", [&] { screen.ExitLoopClosure()(); });

    auto update_layout = ftxui::Container::Vertical({
        name_input, stock_input, price_input,
        ftxui::Container::Horizontal({ save_btn, cancel2_btn })
        });

    auto update_renderer = ftxui::Renderer(update_layout, [&] {
        return ftxui::vbox({
            ftxui::text("✏️ Update Medicine Details") | ftxui::bold | ftxui::color(ftxui::Color::Yellow) | ftxui::center,
            ftxui::separator(),
            ftxui::hbox(ftxui::text("Name: "), name_input->Render()) | ftxui::center,
            ftxui::hbox(ftxui::text("Stock: "), stock_input->Render()) | ftxui::center,
            ftxui::hbox(ftxui::text("Price (RM): "), price_input->Render()) | ftxui::center,
            ftxui::separator(),
            ftxui::hbox(save_btn->Render(), ftxui::text("   "), cancel2_btn->Render()) | ftxui::center
            }) | ftxui::borderRounded | ftxui::center;
        });

    screen.Loop(update_renderer);

    if (!updated) return;

    // Step 4: Save changes to database
    try {
        // Fetch old values for logging
        sql::PreparedStatement* oldStmt = con->prepareStatement(
            "SELECT name, stock, price FROM medicines WHERE medicine_id=?"
        );
        oldStmt->setInt(1, medID);
        sql::ResultSet* oldRes = oldStmt->executeQuery();
        oldRes->next();
        string oldName = oldRes->getString("name").asStdString();
        int oldStock = oldRes->getInt("stock");
        double oldPrice = oldRes->getDouble("price");
        delete oldRes;
        delete oldStmt;

        sql::PreparedStatement* pstmt = con->prepareStatement(
            "UPDATE medicines SET name=?, stock=?, price=? WHERE medicine_id=?"
        );
        pstmt->setString(1, name);
        pstmt->setInt(2, stoi(stock_str));
        pstmt->setDouble(3, stod(price_str));
        pstmt->setInt(4, medID);
        pstmt->executeUpdate();
        delete pstmt;

        // Log update
        sql::PreparedStatement* logStmt = con->prepareStatement(
            "INSERT INTO medicine_log (medicine_id, updated_by, updated_field, old_value, new_value) "
            "VALUES (?, ?, ?, ?, ?)"
        );

        logStmt->setInt(1, medID);
        logStmt->setInt(2, userID);

        if (oldName != name) {
            logStmt->setString(3, "Name");
            logStmt->setString(4, oldName);
            logStmt->setString(5, name);
            logStmt->executeUpdate();
        }
        if (oldStock != stoi(stock_str)) {
            logStmt->setString(3, "Stock");
            logStmt->setString(4, to_string(oldStock));
            logStmt->setString(5, stock_str);
            logStmt->executeUpdate();
        }
        if (oldPrice != stod(price_str)) {
            logStmt->setString(3, "Price");
            logStmt->setString(4, to_string(oldPrice));
            logStmt->setString(5, price_str);
            logStmt->executeUpdate();
        }

        delete logStmt;

        showMessage("✅ Success", "Medicine details updated successfully!", ftxui::Color::Green);
    }
    catch (sql::SQLException& e) {
        showMessage("❌ Error", e.what(), ftxui::Color::Red);
    }
}


// Soft delete medicine (Admin only)
void deleteMedicine(sql::Connection* con) {
    system("cls");
    viewMedicinesStock(con);

    string id_str;
    bool confirmed = false;
    auto screen = ScreenInteractive::TerminalOutput();

    auto id_input = Input(&id_str, "Enter Medicine ID to delete");
    auto confirm_btn = Button("🗑 Confirm Delete", [&] {
        if (id_str.empty()) return;
        confirmed = true;
        screen.ExitLoopClosure()();
        });
    auto cancel_btn = Button("❌ Cancel", [&] { screen.ExitLoopClosure()(); });

    auto layout = Container::Vertical({
        id_input,
        Container::Horizontal({ confirm_btn, cancel_btn })
        });

    auto renderer = Renderer(layout, [&] {
        return vbox({
            text("⚠️ DELETE MEDICINE") | bold | color(Color::Red) | center,
            separator(),
            hbox(text("Medicine ID: "), id_input->Render()) | center,
            separator(),
            hbox(confirm_btn->Render(), text("   "), cancel_btn->Render()) | center,
            text("Click Confirm or Cancel") | dim | center
            }) | borderRounded | center;
        });

    screen.Loop(renderer);

    if (!confirmed) return;

    try {
        int id = stoi(id_str);
        sql::PreparedStatement* check = con->prepareStatement(
            "SELECT name, price FROM medicines WHERE medicine_id=?"
        );
        check->setInt(1, id);
        sql::ResultSet* res = check->executeQuery();

        if (!res->next()) {
            showMessage("⚠️ Warning", "No medicine found!", Color::Yellow);
            delete res;
            delete check;
            return;
        }

        string name = res->getString("name");
        double price = res->getDouble("price");
        delete res;
        delete check;

        // 🟡 Confirmation dialog
        bool proceed = confirmAction("Confirm Delete", "Delete " + name + " (RM " + to_string(price) + ")?");
        if (!proceed) {
            showMessage("🟡 Cancelled", "Deletion cancelled.", Color::Yellow);
            return;
        }

        sql::PreparedStatement* pstmt = con->prepareStatement("DELETE FROM medicines WHERE medicine_id=?");
        pstmt->setInt(1, id);
        int rows = pstmt->executeUpdate();
        delete pstmt;

        if (rows > 0)
            showMessage("✅ Success", "Medicine deleted successfully!", Color::Green);
        else
            showMessage("⚠️ Warning", "No record found.", Color::Yellow);
    }
    catch (sql::SQLException& e) {
        showMessage("❌ Error", e.what(), Color::Red);
    }
}

// Dispense medicine (Staff only, after prescription approved) useless
void dispenseMedicine(sql::Connection* con) {
    system("cls");
    viewMedicinesStock(con);
    int medID = getValidatedInt("Enter Medicine ID to dispense: ");
    int qty = getValidatedInt("Enter quantity to dispense: ");

    try {
        // Reduce stock
        sql::PreparedStatement* pstmt = con->prepareStatement(
            "UPDATE medicines SET stock = stock - ? WHERE medicine_id=? AND stock >= ?"
        );
        pstmt->setInt(1, qty);
        pstmt->setInt(2, medID);
        pstmt->setInt(3, qty);

        int rows = pstmt->executeUpdate();
        delete pstmt;

        if (rows > 0)
            printColoredCenter("Medicine dispensed successfully.", "green");
        else
            printColoredCenter("Not enough stock or invalid medicine ID.", "red");

    }
    catch (sql::SQLException& e) {
        cerr << "Database error: " << e.what() << endl;
    }
}

// Staff adds stock only (cannot change price)
void addMedicineStock(sql::Connection* con, int userID) {
    system("cls");
	viewMedicinesStock(con);
    auto screen = ScreenInteractive::Fullscreen();

    string medID_str, qty_str;
    bool success = false;

    auto med_input = Input(&medID_str, "Enter Medicine ID");
    auto qty_input = Input(&qty_str, "Enter quantity to add");

    auto add_btn = Button("➕ Add Stock", [&] {

        // ===== EMPTY CHECK =====
        if (medID_str.empty() || qty_str.empty()) {
            showMessage("⚠️ Warning", "Medicine ID and Quantity cannot be empty.", Color::Yellow);
            return;
        }

        // ===== DIGIT ONLY CHECK =====
        if (!all_of(medID_str.begin(), medID_str.end(), ::isdigit) ||
            !all_of(qty_str.begin(), qty_str.end(), ::isdigit)) {
            showMessage("⚠️ Invalid Input", "Please enter valid positive integers only.", Color::Yellow);
            return;
        }

        int medID = stoi(medID_str);
        int qty = stoi(qty_str);

        // ===== NEGATIVE / ZERO CHECK =====
        if (medID <= 0 || qty <= 0) {
            showMessage("⚠️ Invalid Input", "Values must be greater than zero.", Color::Yellow);
            return;
        }

        try {
            // ===== CHECK MEDICINE EXISTS =====
            sql::PreparedStatement* checkStmt = con->prepareStatement(
                "SELECT stock FROM medicines WHERE medicine_id=?"
            );
            checkStmt->setInt(1, medID);
            sql::ResultSet* res = checkStmt->executeQuery();

            if (!res->next()) {
                delete res;
                delete checkStmt;
                showMessage("⚠️ Warning", "Medicine ID not found.", Color::Yellow);
                return;
            }

            int oldStock = res->getInt("stock");
            delete res;
            delete checkStmt;

            // ===== UPDATE STOCK =====
            sql::PreparedStatement* pstmt2 = con->prepareStatement(
                "UPDATE medicines SET stock = stock + ? WHERE medicine_id=?"
            );
            pstmt2->setInt(1, qty);
            pstmt2->setInt(2, medID);
            pstmt2->executeUpdate();
            delete pstmt2;

            // ===== INSERT LOG =====
            sql::PreparedStatement* logStmt = con->prepareStatement(
                "INSERT INTO medicine_log (medicine_id, updated_by, updated_field, old_value, new_value) "
                "VALUES (?, ?, 'stock', ?, ?)"
            );
            logStmt->setInt(1, medID);
            logStmt->setInt(2, userID);
            logStmt->setString(3, to_string(oldStock));
            logStmt->setString(4, to_string(oldStock + qty));
            logStmt->executeUpdate();
            delete logStmt;

            showMessage("✅ Success", "Stock updated successfully!", Color::Green);
            success = true;
            screen.ExitLoopClosure()();
        }
        catch (sql::SQLException& e) {
            showMessage("❌ Error", e.what(), Color::Red);
        }
        });

    auto cancel_btn = Button("❌ Cancel", [&] {
        screen.ExitLoopClosure()();
        });

    auto layout = Container::Vertical({
        med_input,
        qty_input,
        Container::Horizontal({ add_btn, cancel_btn })
        });

    auto renderer = Renderer(layout, [&] {
        return vbox({
            text("💊 ADD MEDICINE STOCK") | bold | color(Color::Cyan) | center,
            separator(),
            hbox(text("Medicine ID: "), med_input->Render()) | center,
            hbox(text("Quantity: "), qty_input->Render()) | center,
            separator(),
            hbox(add_btn->Render(), text("   "), cancel_btn->Render()) | center
            }) | borderRounded | center | size(HEIGHT, LESS_THAN, 25);
        });

    screen.Loop(renderer);
}

void viewMedicineLogs(sql::Connection* con) {
    system("cls");
    auto screen = ftxui::ScreenInteractive::Fullscreen();

    vector<vector<string>> data;

    try {
        sql::Statement* stmt = con->createStatement();
        sql::ResultSet* res = stmt->executeQuery(
            "SELECT l.log_id, l.medicine_id, m.name, l.updated_field, "
            "l.old_value, l.new_value, u.username, l.updated_at "
            "FROM medicine_log l "
            "JOIN medicines m ON l.medicine_id = m.medicine_id "
            "JOIN users u ON l.updated_by = u.user_id "
            "ORDER BY l.updated_at DESC"
        );

        while (res->next()) {
            data.push_back({
                to_string(res->getInt("log_id")),
                to_string(res->getInt("medicine_id")),
                res->getString("name").asStdString(),
                res->getString("updated_field").asStdString(),
                res->getString("old_value").asStdString(),
                res->getString("new_value").asStdString(),
                res->getString("username").asStdString(),
                res->getString("updated_at").asStdString()
                });
        }

        delete res;
        delete stmt;
    }
    catch (sql::SQLException& e) {
        showMessage("❌ Database Error", e.what(), ftxui::Color::Red);
        return;
    }

    auto back_btn = Button("🔙 Back", [&] {
        screen.ExitLoopClosure()();
        });

    auto renderer = Renderer([&] {
        Elements rows;

        // Title
        rows.push_back(
            text("📜 MEDICINE LOG HISTORY")
            | bold | color(Color::Cyan) | center
        );
        rows.push_back(separator());

        // Header
        rows.push_back(
            text(formatRow({
                {"Log ID", 7},
                {"Med ID", 7},
                {"Medicine", 20},
                {"Field", 14},
                {"Old Value", 14},
                {"New Value", 14},
                {"Updated By", 15},
                {"Timestamp", 22}
                }))
            | bold | center
        );
        rows.push_back(separator());

        // Data rows
        if (data.empty()) {
            rows.push_back(
                text("No medicine logs found.")
                | color(Color::Yellow) | center
            );
        }
        else {
            for (const auto& row : data) {
                rows.push_back(
                    text(formatRow({
                        {row[0], 7},
                        {row[1], 7},
                        {row[2], 20},
                        {row[3], 14},
                        {row[4], 14},
                        {row[5], 14},
                        {row[6], 15},
                        {row[7], 22}
                        }))
                    | center
                );
            }
        }

        rows.push_back(separator());

        return vbox(std::move(rows))
            | borderRounded
            | center
            | size(HEIGHT, LESS_THAN, 42);
        });

    auto handler = CatchEvent(renderer, [&](Event e) {
        if (e == Event::Escape) {
            screen.ExitLoopClosure()();
            return true;
        }
        return false;
        });

    screen.Loop(handler);
}

