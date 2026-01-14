#include "doctor.h"
#include "formatting/input_validation.h"
#include "formatting/format_utils.h"
#include <cppconn/prepared_statement.h>
#include <cppconn/resultset.h>
#include <ftxui/component/screen_interactive.hpp>
#include <ftxui/component/component.hpp>
#include <ftxui/dom/elements.hpp>
#include <iostream>
#include <sstream>
#include <iomanip>
using namespace std;
using namespace ftxui;
using namespace sql;
using namespace chrono;
using namespace this_thread;

// =========================================================
// Helper: Clear terminal screen
// =========================================================
inline void clearScreen() {
#ifdef _WIN32
    system("cls");
#else
    system("clear");
#endif
}
// =========================================================
// View All Doctors (FTXUI)
// =========================================================
void viewDoctors(sql::Connection* con) {
	clearScreen();
    auto screen = ScreenInteractive::TerminalOutput();
    vector<vector<string>> rows;

    try {
        sql::Statement* stmt = con->createStatement();
        sql::ResultSet* res = stmt->executeQuery(
            "SELECT doctor_id, name, ic_number, specialty, phone, email FROM doctors"
        );

        // Table header
        rows.push_back({ "ID", "Name", "IC Number", "Specialty", "Phone", "Email" });

        // Data rows
        while (res->next()) {
            rows.push_back({
                to_string(res->getInt("doctor_id")),
                res->getString("name").asStdString(),
                res->getString("ic_number").asStdString(),
                res->getString("specialty").asStdString(),
                res->getString("phone").asStdString(),
                res->getString("email").asStdString()
                });
        }

        delete res;
        delete stmt;
    }
    catch (sql::SQLException& e) {
        showMessage("❌ Database Error", e.what(), Color::Red);
        return;
    }

    if (rows.size() <= 1) {
        showMessage("ℹ️ Info", "No doctor records found.", Color::Yellow);
        return;
    }

    // Build table elements
    Elements table_elements;
    for (size_t i = 0; i < rows.size(); ++i) {
        Elements cols;
        for (const auto& col : rows[i])
            cols.push_back(text(col) | center | size(WIDTH, EQUAL, 18));

        auto row_box = hbox(std::move(cols)) | border;
        if (i == 0) row_box = row_box | bgcolor(Color::Blue) | color(Color::White) | bold;
        table_elements.push_back(row_box);
    }

    auto table_box = vbox(std::move(table_elements));

    auto renderer = Renderer([&] {
        return vbox({
            text("👨‍⚕️ DOCTOR LIST") | bold | color(Color::Cyan) | center,
            separator(),
            table_box | frame | borderRounded,
            separator(),
            text("Press ESC or ENTER to return") | dim | center
            }) | center;
        });

    auto ui = CatchEvent(renderer, [&](Event e) {
        if (e == Event::Escape || e == Event::Return) {
            screen.ExitLoopClosure()();
            return true;
        }
        return false;
        });

    thread([&] {
        sleep_for(milliseconds(600));
        screen.ExitLoopClosure()();
        }).detach();

    screen.Loop(renderer);
}

void searchDoctors(sql::Connection* con) {
    clearScreen();
    auto screen = ScreenInteractive::TerminalOutput();

    vector<vector<string>> all_rows;
    vector<vector<string>> rows;

    string search_query;
    auto search_input = Input(&search_query, "Search ID / Name / Specialty");

    try {
        sql::Statement* stmt = con->createStatement();
        sql::ResultSet* res = stmt->executeQuery(
            "SELECT doctor_id, name, ic_number, specialty, phone, email FROM doctors"
        );

        // Header
        all_rows.push_back({ "ID", "Name", "IC Number", "Specialty", "Phone", "Email" });

        while (res->next()) {
            all_rows.push_back({
                to_string(res->getInt("doctor_id")),
                res->getString("name").asStdString(),
                res->getString("ic_number").asStdString(),
                res->getString("specialty").asStdString(),
                res->getString("phone").asStdString(),
                res->getString("email").asStdString()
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
        showMessage("ℹ️ Info", "No doctor records found.", Color::Yellow);
        return;
    }

    auto renderer = Renderer(search_input, [&] {
        rows.clear();
        rows.push_back(all_rows[0]); // header

        // Filtering
        for (size_t i = 1; i < all_rows.size(); ++i) {
            const auto& row = all_rows[i];

            if (search_query.empty() ||
                row[0].find(search_query) != string::npos || // ID
                row[1].find(search_query) != string::npos || // Name
                row[3].find(search_query) != string::npos) { // Specialty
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
            text("👨‍⚕️ DOCTOR LIST")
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


// =========================================================
// Add Doctor (FTXUI Form)
// =========================================================
void addDoctor(sql::Connection* con) {
    clearScreen();
    string name, ic, specialty, phone, email;
    bool done = false;
    auto screen = ScreenInteractive::TerminalOutput();

    auto input_name = Input(&name, "Enter name");
    auto input_ic = Input(&ic, "Enter IC number");
    auto input_spec = Input(&specialty, "Enter specialty");
    auto input_phone = Input(&phone, "Enter phone");
    auto input_email = Input(&email, "Enter email");

    auto add_btn = Button("✅ Add Doctor", [&] {
        string error_msg;

        if (!validateDoctorInput(name, ic, specialty, phone, email, error_msg)) {
            showMessage("⚠️ Validation Error", error_msg, Color::Yellow);
            return;
        }

        try {
            sql::PreparedStatement* userStmt = con->prepareStatement(
                "INSERT INTO users (username, password, role) VALUES (?, ?, 'Doctor')");
            userStmt->setString(1, name);
            userStmt->setString(2, "df12b65401029cab");
            userStmt->executeUpdate();
            delete userStmt;

            sql::Statement* stmt = con->createStatement();
            sql::ResultSet* res = stmt->executeQuery("SELECT LAST_INSERT_ID() AS uid");
            res->next();
            int userID = res->getInt("uid");
            delete res;
            delete stmt;

            sql::PreparedStatement* pstmt = con->prepareStatement(
                "INSERT INTO doctors (name, ic_number, specialty, phone, email, user_id) VALUES (?, ?, ?, ?, ?, ?)");
            pstmt->setString(1, name);
            pstmt->setString(2, ic);
            pstmt->setString(3, specialty);
            pstmt->setString(4, phone);
            pstmt->setString(5, email);
            pstmt->setInt(6, userID);
            pstmt->executeUpdate();
            delete pstmt;

            done = true;
            screen.ExitLoopClosure()();
        }
        catch (sql::SQLException& e) {
            cerr << "Database error: " << e.what() << endl;
        }
        });

    auto cancel_btn = Button("❌ Cancel", [&] {
        screen.ExitLoopClosure()();
        });

    auto layout = Container::Vertical({
        input_name, input_ic, input_spec, input_phone, input_email,
        Container::Horizontal({ add_btn, cancel_btn })
        });

    auto renderer = Renderer(layout, [&] {
        return vbox({
            text("➕ ADD NEW DOCTOR") | bold | color(Color::Green) | center,
            separator(),
            hbox(text("Name: "), input_name->Render()) | center,
            hbox(text("IC: "), input_ic->Render()) | center,
            hbox(text("Specialty: "), input_spec->Render()) | center,
            hbox(text("Phone: "), input_phone->Render()) | center,
            hbox(text("Email: "), input_email->Render()) | center,
            separator(),
            hbox(add_btn->Render(), text("   "), cancel_btn->Render()) | center,
            separator(),
            text("Use TAB to navigate, ENTER to confirm") | dim | center
            }) | borderRounded | center;
        });

    screen.Loop(renderer);
    clearScreen();

    if (done)
        printColoredCenter("Doctor added successfully!", "green");
}

// =========================================================
// Delete Doctor (with confirmation dialog)
// =========================================================
void deleteDoctor(sql::Connection* con) {
	clearScreen();
    viewDoctors(con); // Display current doctors
    auto screen = ScreenInteractive::TerminalOutput();

    string id_str;
    bool confirmed = false;

    // Step 1: Enter Doctor ID
    auto id_input = Input(&id_str, "Enter Doctor ID to delete");

    auto fetch_btn = Button("🔍 Fetch Details", [&] {
        if (!id_str.empty()) {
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
            text("🩺 DELETE DOCTOR") | bold | color(Color::Yellow) | center,
            separator(),
            hbox(text("Doctor ID: "), id_input->Render()) | center,
            separator(),
            hbox(fetch_btn->Render(), text("   "), cancel_btn->Render()) | center
            }) | borderRounded | center;
        });

    screen.Loop(input_renderer);

    if (!confirmed) {
        showMessage("🟡 Cancelled", "Doctor deletion cancelled.", Color::Yellow);
        return;
    }

    int docID = stoi(id_str);
    string doctorName;

    // Step 2: Fetch doctor details
    try {
        sql::PreparedStatement* pstmt = con->prepareStatement(
            "SELECT name FROM doctors WHERE doctor_id=?"
        );
        pstmt->setInt(1, docID);
        sql::ResultSet* res = pstmt->executeQuery();

        if (!res->next()) {
            showMessage("⚠️ Not Found", "No doctor found with that ID.", Color::Yellow);
            delete res;
            delete pstmt;
            return;
        }

        doctorName = res->getString("name");
        delete res;
        delete pstmt;
    }
    catch (sql::SQLException& e) {
        showMessage("❌ Error", e.what(), Color::Red);
        return;
    }

    // Step 3: Confirmation screen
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
            text("⚠️ CONFIRM DELETE") | bold | color(Color::Yellow) | center,
            separator(),
            text("You are about to delete:") | center,
            text(doctorName) | bold | color(Color::Red) | center,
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
        showMessage("🟡 Cancelled", "Doctor deletion cancelled.", Color::Yellow);
        return;
    }

    // Step 4: Delete doctor
    try {
        sql::PreparedStatement* delStmt = con->prepareStatement(
            "DELETE FROM doctors WHERE doctor_id=?"
        );
        delStmt->setInt(1, docID);
        int rows = delStmt->executeUpdate();
        delete delStmt;

        if (rows > 0)
            showMessage("✅ Success", "Doctor deleted successfully!", Color::Green);
        else
            showMessage("⚠️ Warning", "No doctor found!", Color::Yellow);
    }
    catch (sql::SQLException& e) {
        showMessage("❌ Error", e.what(), Color::Red);
    }
}



// =========================================================
// 📝 Update Doctor Info (FTXUI)
// =========================================================
void updateDoctor(sql::Connection* con) {
	clearScreen();
    viewDoctors(con); // Show current doctors first
    auto screen = ScreenInteractive::TerminalOutput();

    string id_str, name, ic, specialty, phone, email;
    bool confirmed = false;

    // Step 1: Ask for Doctor ID
    auto id_input = Input(&id_str, "Enter Doctor ID to Update");

    auto fetch_btn = Button("🔍 Fetch Details", [&] {
        if (!id_str.empty()) {
            confirmed = true;
            screen.ExitLoopClosure()();
        }
        });
    auto cancel_btn = Button("❌ Cancel", [&] { screen.ExitLoopClosure()(); });

    auto id_layout = Container::Vertical({
        id_input,
        Container::Horizontal({ fetch_btn, cancel_btn })
        });

    auto id_renderer = Renderer(id_layout, [&] {
        return vbox({
            text("✏️ UPDATE DOCTOR") | bold | color(Color::Yellow) | center,
            separator(),
            hbox(text("Doctor ID: "), id_input->Render()) | center,
            separator(),
            hbox(fetch_btn->Render(), text("   "), cancel_btn->Render()) | center
            }) | borderRounded | center;
        });

    screen.Loop(id_renderer);
    if (!confirmed) return;

    int id = stoi(id_str);

    // Step 2: Fetch current doctor info
    try {
        sql::PreparedStatement* pstmt = con->prepareStatement("SELECT * FROM doctors WHERE doctor_id=?");
        pstmt->setInt(1, id);
        sql::ResultSet* res = pstmt->executeQuery();

        if (!res->next()) {
            showMessage("⚠️ Not Found", "No doctor found with this ID.", Color::Yellow);
            delete res;
            delete pstmt;
            return;
        }

        name = res->getString("name").asStdString();
        ic = res->getString("ic_number").asStdString();
        specialty = res->getString("specialty").asStdString();
        phone = res->getString("phone").asStdString();
        email = res->getString("email").asStdString();

        delete res;
        delete pstmt;
    }
    catch (sql::SQLException& e) {
        showMessage("❌ Error", e.what(), Color::Red);
        return;
    }

    // Step 3: Update fields
    bool updated = false;

    auto name_input = Input(&name, "Name");
    auto ic_input = Input(&ic, "IC Number");
    auto specialty_input = Input(&specialty, "Specialty");
    auto phone_input = Input(&phone, "Phone");
    auto email_input = Input(&email, "Email");

    auto save_btn = Button("💾 Save Changes", [&] {
        string error_msg;

        if (!validateDoctorInput(name, ic, specialty, phone, email, error_msg)) {
            showMessage("⚠️ Validation Error", error_msg, Color::Yellow);
            return;
        }
        updated = true;
        screen.ExitLoopClosure()();
        });
    auto cancel2_btn = Button("❌ Cancel", [&] { screen.ExitLoopClosure()(); });

    auto update_layout = Container::Vertical({
        name_input, ic_input, specialty_input, phone_input, email_input,
        Container::Horizontal({ save_btn, cancel2_btn })
        });

    auto update_renderer = Renderer(update_layout, [&] {
        return vbox({
            text("✏️ Update Doctor Details") | bold | color(Color::Yellow) | center,
            separator(),
            hbox(text("Name: "), name_input->Render()) | center,
            hbox(text("IC Number: "), ic_input->Render()) | center,
            hbox(text("Specialty: "), specialty_input->Render()) | center,
            hbox(text("Phone: "), phone_input->Render()) | center,
            hbox(text("Email: "), email_input->Render()) | center,
            separator(),
            hbox(save_btn->Render(), text("   "), cancel2_btn->Render()) | center
            }) | borderRounded | center;
        });

    screen.Loop(update_renderer);

    if (!updated) return;

    // Step 4: Save changes to database
    try {
        sql::PreparedStatement* pstmt = con->prepareStatement(
            "UPDATE doctors SET name=?, ic_number=?, specialty=?, phone=?, email=? WHERE doctor_id=?"
        );
        pstmt->setString(1, name);
        pstmt->setString(2, ic);
        pstmt->setString(3, specialty);
        pstmt->setString(4, phone);
        pstmt->setString(5, email);
        pstmt->setInt(6, id);
        pstmt->executeUpdate();
        delete pstmt;

        showMessage("✅ Success", "Doctor details updated successfully!", Color::Green);
    }
    catch (sql::SQLException& e) {
        showMessage("❌ Error", e.what(), Color::Red);
    }
}

// =========================================================
// 🔒 Update Doctor Password (FTXUI)
// =========================================================
void updateDoctorPassword(sql::Connection* con, int user_id) {
    clearScreen();
    auto screen = ScreenInteractive::TerminalOutput();

    string current_password, new_password, confirm_password;
    bool updated = false;
    string error_message;

    auto input_option_password = InputOption();
    input_option_password.password = true;

    auto current_input = Input(&current_password, "Enter Current Password", input_option_password);
    auto new_input = Input(&new_password, "Enter New Password", input_option_password);
    auto confirm_input = Input(&confirm_password, "Confirm New Password", input_option_password);

    auto update_btn = Button("🔐 Update Password", [&] {
        try {
            sql::PreparedStatement* checkStmt = con->prepareStatement(
                "SELECT password FROM users WHERE user_id=?"
            );
            checkStmt->setInt(1, user_id);
            sql::ResultSet* res = checkStmt->executeQuery();

            if (!res->next()) {
                error_message = "User not found!";
                delete res;
                delete checkStmt;
                return;
            }

            string storedHash = res->getString("password");
            delete res;
            delete checkStmt;

            if (hashPassword(current_password) != storedHash) {
                error_message = "Incorrect current password!";
                return;
            }

            if (new_password != confirm_password) {
                error_message = "New passwords do not match!";
                return;
            }

            sql::PreparedStatement* updateStmt = con->prepareStatement(
                "UPDATE users SET password=? WHERE user_id=?"
            );
            updateStmt->setString(1, hashPassword(new_password));
            updateStmt->setInt(2, user_id);
            int rows = updateStmt->executeUpdate();
            delete updateStmt;

            if (rows > 0) {
                updated = true;
                screen.ExitLoopClosure()();
            }
            else {
                error_message = "Password update failed!";
            }
        }
        catch (sql::SQLException& e) {
            error_message = e.what();
        }
        });

    auto cancel_btn = Button("❌ Cancel", [&] { screen.ExitLoopClosure()(); });

    auto layout = Container::Vertical({
        current_input,
        new_input,
        confirm_input,
        Container::Horizontal({ update_btn, cancel_btn })
        });

    auto renderer = Renderer(layout, [&] {
        vector<Element> elements = {
            text("🔑 UPDATE PASSWORD") | bold | color(Color::BlueLight) | center,
            separator(),
            hbox(text("Current: "), current_input->Render()) | center,
            hbox(text("New: "), new_input->Render()) | center,
            hbox(text("Confirm: "), confirm_input->Render()) | center,
            separator(),
            hbox(update_btn->Render(), text("   "), cancel_btn->Render()) | center,
        };

        if (!error_message.empty()) {
            elements.push_back(separator());
            elements.push_back(text(error_message) | color(Color::Red) | center);
        }

        return vbox(elements) | borderRounded | center;
        });

    screen.Loop(renderer);
    clearScreen();

    if (updated)
        printColoredCenter("Password updated successfully!", "green");
}
