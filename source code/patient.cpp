#include "patient.h"
#include "formatting/input_validation.h"
#include <cppconn/prepared_statement.h>
#include <cppconn/resultset.h>
#include <iostream>
#include <iomanip>
#include <regex>
#include "formatting/format_utils.h"
#include <ftxui/dom/table.hpp>
#include <ftxui/component/screen_interactive.hpp>
#include <ftxui/component/component.hpp>
#include <ftxui/dom/elements.hpp>

using namespace ftxui;
using namespace std;
using namespace chrono;
using namespace this_thread;

// Use same menu helper from main.cpp
extern int showFTXUIMenu(const std::string& title, const std::vector<std::string>& options);

void searchPatient(sql::Connection* con) {
    system("cls");
    auto screen = ScreenInteractive::TerminalOutput();

    vector<vector<string>> all_rows;
    vector<vector<string>> rows;

    string search_query;
    auto search_input = Input(&search_query, "Search ID / Name / IC");

    try {
        sql::Statement* stmt = con->createStatement();
        sql::ResultSet* res = stmt->executeQuery(
            "SELECT patient_id, name, ic_number, age, gender, phone, patient_type "
            "FROM patients"
        );

        // Header
        all_rows.push_back({
            "ID", "Name", "IC Number", "Age", "Gender", "Phone", "Type"
            });

        while (res->next()) {
            all_rows.push_back({
                to_string(res->getInt("patient_id")),
                res->getString("name").asStdString(),
                res->getString("ic_number").asStdString(),
                to_string(res->getInt("age")),
                res->getString("gender").asStdString(),
                res->getString("phone").asStdString(),
                res->getString("patient_type").asStdString()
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
        showMessage("ℹ️ Info", "No patient records found.", Color::Yellow);
        return;
    }

    auto renderer = Renderer(search_input, [&] {
        rows.clear();
        rows.push_back(all_rows[0]); // header

        // Live filtering
        for (size_t i = 1; i < all_rows.size(); ++i) {
            const auto& row = all_rows[i];

            if (search_query.empty() ||
                row[0].find(search_query) != string::npos || // ID
                row[1].find(search_query) != string::npos || // Name
                row[2].find(search_query) != string::npos) { // IC
                rows.push_back(row);
            }
        }

        Elements table_elements;
        for (size_t i = 0; i < rows.size(); ++i) {
            Elements cols;
            for (const auto& col : rows[i]) {
                cols.push_back(
                    text(col)
                    | center
                    | size(WIDTH, EQUAL, 18)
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
            text("👤 PATIENT LIST")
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


// 🏥 Add new patient (staff)
void addPatient(sql::Connection* con, int staffID) {
    system("cls");
    string name, ic, age_str, gender, phone, type;
    string error_msg;
    bool confirmed = false;

    auto screen = ScreenInteractive::TerminalOutput();

    // Inputs
    auto name_input = Input(&name, "Full Name");
    auto ic_input = Input(&ic, "IC Number");
    auto age_input = Input(&age_str, "Age");
    auto gender_input = Input(&gender, "Gender (Male/Female)");
    auto phone_input = Input(&phone, "Phone Number");
    auto type_input = Input(&type, "Patient Type (Local/Non-Local)");

    // Confirm Button
    auto confirm_btn = Button("✅ Add Patient", [&] {
        string error_msg;

        if (!validatePatientInput(name, ic, age_str, gender, phone, type, error_msg)) {
            showMessage("⚠️Validation Error", error_msg, Color::Yellow);
            return;
        }

        confirmed = true;
        screen.ExitLoopClosure()();
        });

    auto cancel_btn = Button("❌ Cancel", [&] {
        screen.ExitLoopClosure()();
        });

    // Layout
    auto layout = Container::Vertical({
        name_input, ic_input, age_input,
        gender_input, phone_input, type_input,
        Container::Horizontal({ confirm_btn, cancel_btn })
        });

    auto renderer = Renderer(layout, [&] {
        return vbox({
            text("➕ ADD NEW PATIENT") | bold | color(Color::Green) | center,
            separator(),
            hbox(text("Name         : "), name_input->Render()),
            hbox(text("IC/Passport  : "), ic_input->Render()),
            hbox(text("Age          : "), age_input->Render()),
            hbox(text("Gender       : "), gender_input->Render()),
            hbox(text("Phone        : "), phone_input->Render()),
            hbox(text("Type         : "), type_input->Render()),
            separator(),
            error_msg.empty()
                ? filler()
                : text(error_msg) | color(Color::Red) | center,
            separator(),
            hbox(confirm_btn->Render(), text("   "), cancel_btn->Render()) | center
            }) | borderRounded | center;
        });

    screen.Loop(renderer);

    if (!confirmed) return;

    // ===== DATABASE INSERT =====
    try {
        int age = stoi(age_str);

        sql::PreparedStatement* pstmt = con->prepareStatement(
            "INSERT INTO patients (name, ic_number, age, gender, phone, patient_type, remark) "
            "VALUES (?, ?, ?, ?, ?, ?, ?)"
        );
        pstmt->setString(1, name);
        pstmt->setString(2, ic);
        pstmt->setInt(3, age);
        pstmt->setString(4, gender);
        pstmt->setString(5, phone);
        pstmt->setString(6, type);
        pstmt->setInt(7, staffID);
        pstmt->executeUpdate();
        delete pstmt;

        showMessage("✅ Success", "Patient added successfully!", Color::Green);
    }
    catch (sql::SQLException& e) {
        showMessage("❌ Database Error", e.what(), Color::Red);
    }
}

// ✏️ Update specific patient field
void updatePatient(sql::Connection* con, int staffID) {
    system("cls");
	viewPatients(con);
    string id_str, name, ic, age_str, gender, phone, type;
    bool confirmed = false;
    auto screen = ScreenInteractive::TerminalOutput();

    auto id_input = Input(&id_str, "Enter Patient ID to Update");

    auto confirm_btn = Button("🔍 Fetch Details", [&] {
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
            text("✏️ UPDATE PATIENT") | bold | color(Color::Yellow) | center,
            separator(),
            hbox(text("Patient ID: "), id_input->Render()) | center,
            separator(),
            hbox(confirm_btn->Render(), text("   "), cancel_btn->Render()) | center
            }) | borderRounded | center;
        });

    screen.Loop(renderer);

    if (!confirmed) return;

    int id = stoi(id_str);
    try {
        sql::PreparedStatement* pstmt = con->prepareStatement(
            "SELECT * FROM patients WHERE patient_id=?"
        );
        pstmt->setInt(1, id);
        sql::ResultSet* res = pstmt->executeQuery();

        if (!res->next()) {
            showMessage("⚠️ Not Found", "No patient found with this ID.", Color::Yellow);
            delete res;
            delete pstmt;
            return;
        }

        // Prefill existing data
        name = res->getString("name").asStdString();
        ic = res->getString("ic_number").asStdString();
        age_str = to_string(res->getInt("age"));
        gender = res->getString("gender").asStdString();
        phone = res->getString("phone").asStdString();
        type = res->getString("patient_type").asStdString();

        delete res;
        delete pstmt;
    }
    catch (sql::SQLException& e) {
        showMessage("❌ Error", e.what(), Color::Red);
        return;
    }

    // Now update
    bool updated = false;
    auto name_input = Input(&name, "Name");
    auto ic_input = Input(&ic, "IC");
    auto age_input = Input(&age_str, "Age");
    auto gender_input = Input(&gender, "Gender");
    auto phone_input = Input(&phone, "Phone");
    auto type_input = Input(&type, "Type");

    auto save_btn = Button("💾 Save Changes", [&] {
        string error_msg;

        if (!validatePatientInput(name, ic, age_str, gender, phone, type, error_msg)) {
            showMessage("⚠️ Validation Error", error_msg, Color::Yellow);
            return;
        }
        updated = true;
        screen.ExitLoopClosure()();
        });
    auto cancel2_btn = Button("❌ Cancel", [&] { screen.ExitLoopClosure()(); });

    auto update_layout = Container::Vertical({
        name_input, ic_input, age_input, gender_input,
        phone_input, type_input,
        Container::Horizontal({ save_btn, cancel2_btn })
        });

    auto update_renderer = Renderer(update_layout, [&] {
        return vbox({
            text("✏️ Update Patient Details") | bold | color(Color::Yellow) | center,
            separator(),
            hbox(text("Name: "), name_input->Render()) | center,
            hbox(text("IC: "), ic_input->Render()) | center,
            hbox(text("Age: "), age_input->Render()) | center,
            hbox(text("Gender: "), gender_input->Render()) | center,
            hbox(text("Phone: "), phone_input->Render()) | center,
            hbox(text("Type: "), type_input->Render()) | center,
            separator(),
            hbox(save_btn->Render(), text("   "), cancel2_btn->Render()) | center
            }) | borderRounded | center;
        });

    screen.Loop(update_renderer);

    if (!updated) return;

    try {
        sql::PreparedStatement* pstmt = con->prepareStatement(
            "UPDATE patients SET name=?, ic_number=?, age=?, gender=?, phone=?, patient_type=? WHERE patient_id=?"
        );
        pstmt->setString(1, name);
        pstmt->setString(2, ic);
        pstmt->setInt(3, stoi(age_str));
        pstmt->setString(4, gender);
        pstmt->setString(5, phone);
        pstmt->setString(6, type);
        pstmt->setInt(7, id);
        pstmt->executeUpdate();
        delete pstmt;

        showMessage("✅ Success", "Patient details updated successfully!", Color::Green);
    }
    catch (sql::SQLException& e) {
        showMessage("❌ Error", e.what(), Color::Red);
    }
}

// 👁️ View all active patients
void viewPatients(sql::Connection* con) {
    system("cls");
    auto screen = ScreenInteractive::TerminalOutput();
    vector<vector<string>> rows;

    try {
        sql::Statement* stmt = con->createStatement();
        sql::ResultSet* res = stmt->executeQuery(
            "SELECT patient_id, name, ic_number, age, gender, phone, patient_type FROM patients"
        );

        // Table header
        rows.push_back({ "ID", "Name", "IC/Passport", "Age", "Gender", "Phone", "Type" });

        // Fetch rows
        while (res->next()) {
            rows.push_back({
                to_string(res->getInt("patient_id")),
                res->getString("name").asStdString(),
                res->getString("ic_number").asStdString(),
                to_string(res->getInt("age")),
                res->getString("gender").asStdString(),
                res->getString("phone").asStdString(),
                res->getString("patient_type").asStdString()
                });
        }
        delete res;
        delete stmt;
    }
    catch (sql::SQLException& e) {
        showMessage("❌ Error", e.what(), Color::Red);
        return;
    }

    if (rows.size() <= 1) {
        showMessage("ℹ️ Info", "No patients found.", Color::Yellow);
        return;
    }

    // Build table using FTXUI Elements
    Elements table_elements;
    for (size_t i = 0; i < rows.size(); ++i) {
        Elements cols;
        for (const auto& col : rows[i]) {
            cols.push_back(text(col) | center | size(WIDTH, EQUAL, 15));
        }

        auto row_box = hbox(std::move(cols)) | border;
        if (i == 0)
            row_box = row_box | bgcolor(Color::Blue) | color(Color::White) | bold;
        table_elements.push_back(row_box);
    }

    auto table_box = vbox(std::move(table_elements));

    auto renderer = Renderer([&] {
        return vbox({
            text("👥 PATIENT LIST") | bold | color(Color::Cyan) | center,
            separator(),
            table_box | frame | borderRounded,
            separator(),
            text("Press ESC or ENTER to continue") | dim | center
            }) | center;
        });

    thread([&] {
        sleep_for(milliseconds(600));
        screen.ExitLoopClosure()();
        }).detach();

    screen.Loop(renderer);
}


// 🗑️ Delete Patients
void deletePatient(sql::Connection* con, int staffID) {
    system("cls");
	viewPatients(con);
    string id_str;
    bool proceed = false;
    auto screen = ScreenInteractive::TerminalOutput();

    auto id_input = Input(&id_str, "Enter Patient ID to Delete");

    auto next_btn = Button("➡️ Next", [&] {
        if (!id_str.empty()) {
            proceed = true;
            screen.ExitLoopClosure()();
        }
        });
    auto cancel_btn = Button("❌ Cancel", [&] { screen.ExitLoopClosure()(); });

    auto layout = Container::Vertical({
        id_input,
        Container::Horizontal({ next_btn, cancel_btn })
        });

    auto renderer = Renderer(layout, [&] {
        return vbox({
            text("⚠️ DELETE PATIENT RECORD") | bold | color(Color::Red) | center,
            separator(),
            hbox(text("Patient ID: "), id_input->Render()) | center,
            separator(),
            hbox(next_btn->Render(), text("   "), cancel_btn->Render()) | center
            }) | borderRounded | center;
        });

    screen.Loop(renderer);

    if (!proceed) return;

    int id = stoi(id_str);
    string patientName;

    // 🔹 Step 1: Check if patient exists
    try {
        sql::PreparedStatement* pstmt = con->prepareStatement(
            "SELECT name FROM patients WHERE patient_id=?"
        );
        pstmt->setInt(1, id);
        sql::ResultSet* res = pstmt->executeQuery();

        if (!res->next()) {
            showMessage("⚠️ Not Found", "No patient found with this ID.", Color::Yellow);
            delete res;
            delete pstmt;
            return;
        }

        patientName = res->getString("name").asStdString();
        delete res;
        delete pstmt;
    }
    catch (sql::SQLException& e) {
        showMessage("❌ Error", e.what(), Color::Red);
        return;
    }

    // 🔹 Step 2: Confirmation dialog
    bool confirmed = false;
    auto confirm_screen = ScreenInteractive::TerminalOutput();

    auto yes_btn = Button("✅ Yes, Delete", [&] {
        confirmed = true;
        confirm_screen.ExitLoopClosure()();
        });

    auto no_btn = Button("❌ No, Cancel", [&] {
        confirmed = false;
        confirm_screen.ExitLoopClosure()();
        });

    auto confirm_layout = Container::Horizontal({ yes_btn, no_btn });

    auto confirm_renderer = Renderer(confirm_layout, [&] {
        return vbox({
            text("⚠️ CONFIRM DELETE") | bold | color(Color::Red) | center,
            separator(),
            text("Are you sure you want to delete this patient?") | center,
            text("Patient: " + patientName + " (ID: " + id_str + ")") | bold | center,
            separator(),
            hbox(yes_btn->Render(), text("   "), no_btn->Render()) | center
            }) | borderRounded | center;
        });

    confirm_screen.Loop(confirm_renderer);

    if (!confirmed) {
        showMessage("ℹ️ Cancelled", "Deletion aborted by user.", Color::Yellow);
        return;
    }

    // 🔹 Step 3: Perform deletion
    try {
        sql::PreparedStatement* pstmt = con->prepareStatement(
            "DELETE FROM patients WHERE patient_id=?"
        );
        pstmt->setInt(1, id);
        int rows = pstmt->executeUpdate();
        delete pstmt;

        if (rows > 0)
            showMessage("✅ Success", "Patient '" + patientName + "' deleted successfully!", Color::Green);
        else
            showMessage("⚠️ Not Found", "No patient found with that ID.", Color::Yellow);
    }
    catch (sql::SQLException& e) {
        showMessage("❌ Error", e.what(), Color::Red);
    }
}

// 🏥 Patient Management Menu
void patientManagementMenu(sql::Connection* con, int staffID) {
    vector<string> menu_items = {
        "1. View Patients",
        "2. Add New Patient",
        "3. Update Patient Details",
        "4. Delete Patient Records",
        "5. Search Patient by Name / IC",
        "6. Back"
    };

    while (true) {
        int choice = showFTXUIMenu("🏥 Patient Management", menu_items);

        if (choice == 0) viewPatients(con);
        else if (choice == 1) addPatient(con, staffID);
        else if (choice == 2) updatePatient(con, staffID);
        else if (choice == 3) deletePatient(con, staffID);
        else if (choice == 4) searchPatient(con);
        else {
            system("cls");
            break; // Back
        }
    }
}