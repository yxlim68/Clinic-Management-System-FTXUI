#include "appointment.h"
#include "formatting/input_validation.h"
#include "formatting/format_utils.h"
#include <cppconn/prepared_statement.h>
#include <cppconn/resultset.h>
#include <iostream>
#include <iomanip>
#include <vector>
#include <ftxui/component/component.hpp>
#include <ftxui/component/screen_interactive.hpp>
#include <ftxui/dom/elements.hpp>
#include <cppconn/statement.h>

using namespace ftxui;
using namespace std;

void handlePatientAppointment(sql::Connection* con, int staffID) {
	system("cls");
    auto screen = ScreenInteractive::Fullscreen();

    // ================= SEARCH STEP =================
    string ic;
    InputOption opt_ic;
    auto ic_input = Input(&ic, "Enter IC / Passport Number", opt_ic);
    bool found = false;
    int patientID = 0;

    auto search_btn = Button("🔍 Search", [&] {
        if (ic.empty()) {
            showMessage("⚠️ Warning", "Please enter IC / Passport number first.", Color::Yellow);
            return;
        }

        try {
            sql::PreparedStatement* pstmt = con->prepareStatement(
                "SELECT * FROM patients WHERE ic_number=?"
            );
            pstmt->setString(1, ic);
            sql::ResultSet* res = pstmt->executeQuery();

            if (res->next()) {
                found = true;
                patientID = res->getInt("patient_id");
                showMessage("✅ Found", "Existing patient record found!", Color::Green);
            }
            else {
                found = false;
                showMessage("🟡 New Patient", "No existing record found. Proceed to registration.", Color::Yellow);
            }

            delete res;
            delete pstmt;
            screen.ExitLoopClosure()(); // Exit search screen and go next
        }
        catch (sql::SQLException& e) {
            showMessage("❌ Error", e.what(), Color::Red);
        }
        });

    auto cancel_btn = Button("❌ Cancel", [&] { screen.ExitLoopClosure()(); });

    auto search_container = Container::Vertical({
        ic_input,
        Container::Horizontal({ search_btn, cancel_btn })
        });

    auto search_renderer = Renderer(search_container, [&] {
        return vbox({
            text("🔎 SEARCH PATIENT") | bold | color(Color::Cyan) | center,
            separator(),
            hbox(text("IC / Passport: "), ic_input->Render()) | center,
            separator(),
            hbox(search_btn->Render(), text("   "), cancel_btn->Render()) | center,
            separator(),
            text("Press ENTER or click to search.") | dim | center
            }) | borderRounded | center;
        });

    screen.Loop(search_renderer);

    // If cancel pressed before searching, just return
    if (ic.empty())
        return;

    // ================= PATIENT DETAILS STEP =================
    string name, phone, gender, address, patient_type, date_str, age_str;

    InputOption opt;
    auto name_input = Input(&name, "Full Name", opt);
    auto age_input = Input(&age_str, "Age", opt);
    auto gender_input = Input(&gender, "Gender (M/F)", opt);
    auto phone_input = Input(&phone, "Phone", opt);
    auto address_input = Input(&address, "Address", opt);
    auto type_input = Input(&patient_type, "Patient Type", opt);
    auto date_input = Input(&date_str, "Appointment Date (YYYY-MM-DD)", opt);

    // Load details if found
    if (found) {
        try {
            sql::PreparedStatement* pstmt = con->prepareStatement(
                "SELECT * FROM patients WHERE patient_id=?"
            );
            pstmt->setInt(1, patientID);
            sql::ResultSet* res = pstmt->executeQuery();

            if (res->next()) {
                name = res->getString("name").asStdString();
                age_str = to_string(res->getInt("age"));
                gender = res->getString("gender").asStdString();
                phone = res->getString("phone").asStdString();
                address = res->getString("address").asStdString();
                patient_type = res->getString("patient_type").asStdString();
            }

            delete res;
            delete pstmt;
        }
        catch (sql::SQLException& e) {
            showMessage("❌ Error", e.what(), Color::Red);
        }
    }

    int selectedDoctorID = 0;
    // SAVE or REGISTER button
    auto save_btn = Button(found ? "💾 Update & Create Appointment" : "💾 Register & Create Appointment", [&] {
        try {
            if (ic.empty() || name.empty() || age_str.empty() || gender.empty() ||
                phone.empty() || address.empty() || patient_type.empty() || date_str.empty()) {
                showMessage("⚠️ Missing Fields", "Please fill all patient details first!", Color::Yellow);
                return;
            }

            if (!found) {
                sql::PreparedStatement* insert = con->prepareStatement(
                    "INSERT INTO patients (ic_number, name, age, gender, phone, address, patient_type) VALUES (?,?,?,?,?,?,?)"
                );
                insert->setString(1, ic);
                insert->setString(2, name);
                insert->setInt(3, stoi(age_str));
                insert->setString(4, gender);
                insert->setString(5, phone);
                insert->setString(6, address);
                insert->setString(7, patient_type);
                insert->executeUpdate();
                delete insert;

                sql::Statement* stmt = con->createStatement();
                sql::ResultSet* rs = stmt->executeQuery("SELECT LAST_INSERT_ID() AS id");
                if (rs->next()) patientID = rs->getInt("id");
                delete rs;
                delete stmt;
            }
            else {
                sql::PreparedStatement* update = con->prepareStatement(
                    "UPDATE patients SET name=?, age=?, gender=?, phone=?, address=?, patient_type=? WHERE patient_id=?"
                );
                update->setString(1, name);
                update->setInt(2, stoi(age_str));
                update->setString(3, gender);
                update->setString(4, phone);
                update->setString(5, address);
                update->setString(6, patient_type);
                update->setInt(7, patientID);
                update->executeUpdate();
                delete update;
            }

            vector<int> doctorIDs;
            vector<string> doctorNames;

            sql::Statement* stmt = con->createStatement();
            sql::ResultSet* res = stmt->executeQuery(
                "SELECT doctor_id, name, specialty FROM doctors"
            );

            while (res->next()) {
                doctorIDs.push_back(res->getInt("doctor_id"));
                doctorNames.push_back(
                    res->getString("name") + " (" + res->getString("specialty") + ")"
                );
            }

            delete res;
            delete stmt;

            int doctorIndex = 0;
            auto doctor_menu = Menu(&doctorNames, &doctorIndex);

            auto select_btn = Button("✅ Select Doctor", [&] {
                selectedDoctorID = doctorIDs[doctorIndex];
                screen.ExitLoopClosure()();
                });

            auto cancel_btn = Button("❌ Cancel", [&] {
                selectedDoctorID = 0;
                screen.ExitLoopClosure()();
                });

            auto doctor_container = Container::Vertical({
                doctor_menu,
                Container::Horizontal({ select_btn, cancel_btn })
                });

            auto doctor_renderer = Renderer(doctor_container, [&] {
                return vbox({
                    text("🩺 SELECT DOCTOR") | bold | center,
                    separator(),
                    doctor_menu->Render() | border,
                    separator(),
                    hbox(select_btn->Render(), text("   "), cancel_btn->Render()) | center
                    }) | borderRounded | center;
                });

            screen.Loop(doctor_renderer);

            if (selectedDoctorID == 0) {
                showMessage("⚠️ Cancelled", "Doctor selection cancelled.", Color::Yellow);
                return;
            }

            // Create appointment
            sql::PreparedStatement* appoint = con->prepareStatement(
                "INSERT INTO appointments (patient_id, doctor_id, appointment_date, status, created_by) "
                "VALUES (?, ?, ?, 'Waiting', ?)"
            );
            appoint->setInt(1, patientID);
            appoint->setInt(2, selectedDoctorID);
            appoint->setString(3, date_str);
            appoint->setInt(4, staffID);
            appoint->executeUpdate();
            delete appoint;

            showMessage("✅ Success", "Appointment created successfully!", Color::Green);
            screen.ExitLoopClosure()();
        }
        catch (sql::SQLException& e) {
            showMessage("❌ Error", e.what(), Color::Red);
        }
        });

    auto back_btn = Button("⬅️ Back", [&] { screen.ExitLoopClosure()(); });

    auto reg_container = Container::Vertical({
        name_input, age_input, gender_input, phone_input, address_input, type_input, date_input,
        Container::Horizontal({ save_btn, back_btn })
        });

    auto reg_renderer = Renderer(reg_container, [&] {
        return vbox({
            text(found ? "👤 EXISTING PATIENT" : "🆕 NEW PATIENT REGISTRATION") | bold | color(Color::Cyan) | center,
            separator(),
            hbox(text("Name: "), name_input->Render()) | center,
            hbox(text("Age: "), age_input->Render()) | center,
            hbox(text("Gender: "), gender_input->Render()) | center,
            hbox(text("Phone: "), phone_input->Render()) | center,
            hbox(text("Address: "), address_input->Render()) | center,
            hbox(text("Type: "), type_input->Render()) | center,
            hbox(text("Appointment Date: "), date_input->Render()) | center,
            separator(),
            hbox(save_btn->Render(), text("   "), back_btn->Render()) | center,
            separator(),
            text("Use TAB to navigate, ENTER to confirm.") | dim | center
            }) | borderRounded | center;
        });

    screen.Loop(reg_renderer);
}


// ============================================================
//  ADMIN / OWNER: View All Appointments (Colored + Centered)
// ============================================================
void viewAllAppointments(sql::Connection* con) {
    auto screen = ftxui::ScreenInteractive::TerminalOutput();

    vector<vector<string>> all_rows;
    vector<vector<string>> rows;

    string search_query;
    auto search_input = ftxui::Input(&search_query, "Search Appt / Patient / Doctor / Status");

    try {
        sql::Statement* stmt = con->createStatement();
        sql::ResultSet* res = stmt->executeQuery(
            "SELECT a.appointment_id, p.name AS patient_name, d.name AS doctor_name, "
            "a.appointment_date, a.status, a.diagnosis, "
            "GROUP_CONCAT(CONCAT(m.name, ' x', pr.quantity) SEPARATOR ', ') AS prescription_list "
            "FROM appointments a "
            "JOIN patients p ON a.patient_id = p.patient_id "
            "JOIN doctors d ON a.doctor_id = d.doctor_id "
            "LEFT JOIN prescriptions pr ON a.appointment_id = pr.appointment_id "
            "LEFT JOIN medicines m ON pr.medicine_id = m.medicine_id "
            "GROUP BY a.appointment_id, p.name, d.name, a.appointment_date, a.status, a.diagnosis "
            "ORDER BY a.appointment_date DESC"
        );

        // Header
        all_rows.push_back({
            "ApptID", "Patient", "Doctor", "Date",
            "Status", "Diagnosis", "Prescription"
            });

        while (res->next()) {
            string prescription =
                res->isNull("prescription_list")
                ? "-"
                : res->getString("prescription_list").asStdString();

            string diagnosis =
                res->isNull("diagnosis")
                ? "-"
                : res->getString("diagnosis").asStdString();

            all_rows.push_back({
                to_string(res->getInt("appointment_id")),
                res->getString("patient_name").asStdString(),
                res->getString("doctor_name").asStdString(),
                res->getString("appointment_date").asStdString(),
                res->getString("status").asStdString(),
                diagnosis,
                prescription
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
        showMessage("ℹ️ Info", "No appointments found.", ftxui::Color::Yellow);
        return;
    }

    vector<int> col_widths = { 8, 20, 20, 15, 15, 20, 75 };

    auto renderer = ftxui::Renderer(search_input, [&] {
        rows.clear();
        rows.push_back(all_rows[0]); // header

        // Filtering logic
        for (size_t i = 1; i < all_rows.size(); ++i) {
            const auto& r = all_rows[i];

            if (search_query.empty() ||
                r[0].find(search_query) != string::npos || // Appt ID
                r[1].find(search_query) != string::npos || // Patient
                r[2].find(search_query) != string::npos || // Doctor
                r[4].find(search_query) != string::npos || // Status
                r[5].find(search_query) != string::npos) { // Diagnosis
                rows.push_back(r);
            }
        }

        ftxui::Elements table_elements;
        for (size_t i = 0; i < rows.size(); ++i) {
            ftxui::Elements cols;
            for (size_t j = 0; j < rows[i].size(); ++j) {
                cols.push_back(
                    ftxui::text(rows[i][j])
                    | ftxui::center
                    | ftxui::size(ftxui::WIDTH, ftxui::EQUAL, col_widths[j])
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
            ftxui::text("📅 ALL APPOINTMENTS")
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
            ftxui::text("Type to search • ESC or ENTER to return")
                | ftxui::dim
                | ftxui::center
            }) | ftxui::center;
        });

    auto ui = ftxui::CatchEvent(renderer, [&](ftxui::Event e) {
        if (e == ftxui::Event::Escape || e == ftxui::Event::Return) {
            screen.ExitLoopClosure()();
            return true;
        }
        return false;
        });

    screen.Loop(ui);
}

void deleteAppointment(sql::Connection* con) {
    system("cls");
    viewAllAppointments(con); // Show existing appointments

    auto screen = ScreenInteractive::TerminalOutput();

    string id_str;
    bool proceed = false;

    // STEP 1: Enter Appointment ID
    auto id_input = Input(&id_str, "Enter Appointment ID to delete");

    auto fetch_btn = Button("🔍 Fetch Details", [&] {
        if (!id_str.empty()) {
            proceed = true;
            screen.ExitLoopClosure()();
        }
        });

    auto cancel_btn = Button("❌ Cancel", [&] {
        screen.ExitLoopClosure()();
        });

    auto input_layout = Container::Vertical({
        id_input,
        Container::Horizontal({ fetch_btn, cancel_btn })
        });

    auto input_renderer = Renderer(input_layout, [&] {
        return vbox({
            text("📅 DELETE APPOINTMENT") | bold | color(Color::Yellow) | center,
            separator(),
            hbox(text("Appointment ID: "), id_input->Render()) | center,
            separator(),
            hbox(fetch_btn->Render(), text("   "), cancel_btn->Render()) | center
            }) | borderRounded | center;
        });

    screen.Loop(input_renderer);

    if (!proceed) {
        showMessage("🟡 Cancelled", "Appointment deletion cancelled.", Color::Yellow);
        return;
    }

    int apptID = stoi(id_str);
    string patientName, doctorName, apptDate;

    // STEP 2: Fetch appointment details
    try {
        sql::PreparedStatement* pstmt = con->prepareStatement(
            "SELECT p.name AS patient, d.name AS doctor, a.appointment_date "
            "FROM appointments a "
            "JOIN patients p ON a.patient_id=p.patient_id "
            "JOIN doctors d ON a.doctor_id=d.doctor_id "
            "WHERE a.appointment_id=?"
        );
        pstmt->setInt(1, apptID);
        sql::ResultSet* res = pstmt->executeQuery();

        if (!res->next()) {
            showMessage("⚠️ Not Found", "No appointment found with that ID.", Color::Yellow);
            delete res;
            delete pstmt;
            return;
        }

        patientName = res->getString("patient");
        doctorName = res->getString("doctor");
        apptDate = res->getString("appointment_date");

        delete res;
        delete pstmt;
    }
    catch (sql::SQLException& e) {
        showMessage("❌ Error", e.what(), Color::Red);
        return;
    }

    // STEP 3: Confirmation screen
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
            text("Patient: " + patientName) | center,
            text("Doctor : " + doctorName) | center,
            text("Date   : " + apptDate) | center,
            separator(),
            hbox(yes_btn->Render(), text("   "), no_btn->Render()) | center,
            separator(),
            text("This action cannot be undone") | dim | center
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
        showMessage("🟡 Cancelled", "Appointment deletion cancelled.", Color::Yellow);
        return;
    }

    // STEP 4: Delete appointment (prescriptions first)
    try {
        sql::PreparedStatement* delPres = con->prepareStatement(
            "DELETE FROM prescriptions WHERE appointment_id=?"
        );
        delPres->setInt(1, apptID);
        delPres->execute();
        delete delPres;

        sql::PreparedStatement* delAppt = con->prepareStatement(
            "DELETE FROM appointments WHERE appointment_id=?"
        );
        delAppt->setInt(1, apptID);
        int rows = delAppt->executeUpdate();
        delete delAppt;

        if (rows > 0)
            showMessage("✅ Success", "Appointment deleted successfully!", Color::Green);
        else
            showMessage("⚠️ Warning", "Appointment not found!", Color::Yellow);
    }
    catch (sql::SQLException& e) {
        showMessage("❌ Error", e.what(), Color::Red);
    }
}



void viewAppointmentsAndManage(sql::Connection* con, int userID) {
    using namespace ftxui;

    try {
        // 1) Resolve doctor_id from user_id
        int doctorID = 0;
        {
            sql::PreparedStatement* docStmt = con->prepareStatement(
                "SELECT doctor_id FROM doctors WHERE user_id=?"
            );
            docStmt->setInt(1, userID);
            sql::ResultSet* docRes = docStmt->executeQuery();
            if (docRes->next()) doctorID = docRes->getInt("doctor_id");
            delete docRes;
            delete docStmt;
        }

        if (doctorID == 0) {
            showMessage("⚠️ No Doctor", "No doctor record found for your account.", Color::Yellow);
            return;
        }

        // 2) Load pending appointments
        vector<int> appt_ids;
        vector<string> appt_display; // text shown in menu
        {
            sql::PreparedStatement* pstmt = con->prepareStatement(
                "SELECT a.appointment_id, p.name, a.appointment_date, a.status "
                "FROM appointments a "
                "JOIN patients p ON a.patient_id = p.patient_id "
                "WHERE a.doctor_id = ? AND a.status IN ('Waiting','In Progress') "
                "ORDER BY a.appointment_date"
            );
            pstmt->setInt(1, doctorID);
            sql::ResultSet* res = pstmt->executeQuery();

            while (res->next()) {
                int id = res->getInt("appointment_id");
                string patient = res->getString("name").asStdString();
                string date = res->getString("appointment_date").asStdString();
                string status = res->getString("status").asStdString();
                ostringstream ss;
                ss << setw(6) << id << " | " << left << setw(25) << patient << " | " << setw(12) << date << " | " << status;
                appt_ids.push_back(id);
                appt_display.push_back(ss.str());
            }
            delete res;
            delete pstmt;
        }

        if (appt_ids.empty()) {
            showMessage("ℹ️ No Appointments", "There are no Waiting or In Progress appointments.", Color::Yellow);
            return;
        }

        // FTXUI screen for selecting appointment
        auto screen = ScreenInteractive::TerminalOutput();
        int selected = 0;
        auto menu = Menu(&appt_display, &selected);

        bool exit_main_menu = false;
        while (!exit_main_menu) {
            // Appointment list view
            auto menu_renderer = Renderer(menu, [&] {
                return vbox({
                    text("🩺 Your Appointments") | bold | center,
                    separator(),
                    menu->Render() | borderRounded | center,
                    separator(),
                    text("Use ↑↓ to navigate, ENTER to select, ESC to return") | dim | center
                    }) | border | center;
                });

            // allow ESC to exit appointment selection
            auto top_ui = CatchEvent(menu_renderer, [&](Event e) {
                if (e == Event::Escape) {
                    exit_main_menu = true;
                    screen.ExitLoopClosure()();
                    return true;
                }
                if (e == Event::Return) {
                    // selecting an appointment -> handled after Loop returns
                    screen.ExitLoopClosure()();
                    return true;
                }
                return false;
                });

            screen.Loop(top_ui);
            if (exit_main_menu) break;

            // User selected appt_display[selected]
            int apptID = appt_ids[selected];

            // Build appointment detail view & actions
            auto makeAppointmentDetailScreen = [&](int apptID) {
                // Fetch patient & appointment info
                string patient_name, patient_ic, patient_phone, patient_address, patient_type;
                int patient_age = 0;
                string appt_date, appt_status, appt_diagnosis;

                try {
                    sql::PreparedStatement* infoStmt = con->prepareStatement(
                        "SELECT p.*, a.appointment_date, a.status, a.diagnosis "
                        "FROM patients p JOIN appointments a ON p.patient_id = a.patient_id "
                        "WHERE a.appointment_id = ?"
                    );
                    infoStmt->setInt(1, apptID);
                    sql::ResultSet* infoRes = infoStmt->executeQuery();
                    if (infoRes->next()) {
                        patient_name = infoRes->getString("name").asStdString();
                        patient_ic = infoRes->getString("ic_number").asStdString();
                        patient_age = infoRes->getInt("age");
                        patient_phone = infoRes->getString("phone").asStdString();
                        patient_address = infoRes->getString("address").asStdString();
                        patient_type = infoRes->getString("patient_type").asStdString();
                        appt_date = infoRes->getString("appointment_date").asStdString();
                        appt_status = infoRes->getString("status").asStdString();
                        appt_diagnosis = infoRes->isNull("diagnosis") ? string("-") : infoRes->getString("diagnosis").asStdString();
                    }
                    delete infoRes;
                    delete infoStmt;
                }
                catch (sql::SQLException& e) {
                    showMessage("❌ Error", e.what(), Color::Red);
                    return;
                }

                // Actions menu for the single appointment
                vector<string> actions = {
                    "1. View Patient Details",
                    "2. View Health Record History",
                    "3. Add Diagnosis / Health Record",
                    "4. Add Prescription & Complete Appointment",
                    "5. Back"
                };
                int action_idx = 0;
                auto action_menu = Menu(&actions, &action_idx);

                bool leave_detail = false;
                while (!leave_detail) {
                    // render appointment header + action menu
                    auto action_renderer = Renderer(action_menu, [&] {
                        return vbox({
                            text("Appointment # " + to_string(apptID)) | bold | center,
                            text(patient_name + "  |  " + appt_date + "  |  " + appt_status) | center,
                            separator(),
                            action_menu->Render() | borderRounded | center,
                            separator(),
                            text("Select action and press ENTER") | dim | center
                            }) | border | center;
                        });

                    auto action_ui = CatchEvent(action_renderer, [&](Event e) {
                        if (e == Event::Escape) {
                            leave_detail = true;
                            screen.ExitLoopClosure()();
                            return true;
                        }
                        if (e == Event::Return) {
                            screen.ExitLoopClosure()();
                            return true;
                        }
                        return false;
                        });

                    screen.Loop(action_ui);
                    if (leave_detail) break;

                    // handle selected action
                    switch (action_idx) {
                    case 0: { // View Patient Details (popup)
                        auto patient_renderer = Renderer([&] {
                            return vbox({
                                text("👤 Patient Details") | bold | center,
                                separator(),
                                text("Name: " + patient_name) | center,
                                text("IC: " + patient_ic) | center,
                                text("Age: " + to_string(patient_age)) | center,
                                text("Phone: " + patient_phone) | center,
                                text("Address: " + patient_address) | center,
                                text("Type: " + patient_type) | center,
                                separator(),
                                text("Press ESC or Ok to return") | dim | center
                                }) | borderRounded | center;
                            });

                        auto ok_btn = Button("OK", [&] { screen.ExitLoopClosure()(); });
                        auto patient_ui = Renderer(ok_btn, [&] {
                            return vbox({
                                patient_renderer->Render(),
                                ok_btn->Render() | center
                                }) | center;
                            });

                        auto popup = CatchEvent(patient_ui, [&](Event e) {
                            if (e == Event::Escape) { screen.ExitLoopClosure()(); return true; }
                            return false;
                            });

                        screen.Loop(popup);
                        break;
                    }
                    case 1: { // View Health Record History (scrollable)
                        // Gather history rows
                        vector<Element> rows;
                        try {
                            sql::PreparedStatement* histStmt = con->prepareStatement(
                                "SELECT a.appointment_id, a.appointment_date, a.status, a.diagnosis, d.name AS doctor_name "
                                "FROM appointments a "
                                "JOIN doctors d ON a.doctor_id = d.doctor_id "
                                "WHERE a.patient_id = (SELECT patient_id FROM appointments WHERE appointment_id=?) "
                                "ORDER BY a.appointment_date DESC"
                            );
                            histStmt->setInt(1, apptID);
                            sql::ResultSet* histRes = histStmt->executeQuery();

                            // header
                            rows.push_back(hbox({
                                text("ApptID") | bold | size(WIDTH, EQUAL, 8),
                                text("Date") | bold | size(WIDTH, EQUAL, 18),
                                text("Doctor") | bold | size(WIDTH, EQUAL, 18),
                                text("Status") | bold | size(WIDTH, EQUAL, 12),
                                text("Diagnosis") | bold | size(WIDTH, EQUAL, 30)
                                }) | bgcolor(Color::DarkCyan) | color(Color::White));

                            bool any = false;
                            while (histRes->next()) {
                                any = true;
                                int aid = histRes->getInt("appointment_id");
                                string adate = histRes->getString("appointment_date").asStdString();
                                string docname = histRes->getString("doctor_name").asStdString();
                                string status = histRes->getString("status").asStdString();
                                string diag = histRes->isNull("diagnosis") ? "-" : histRes->getString("diagnosis").asStdString();

                                rows.push_back(hbox({
                                    text(to_string(aid)) | size(WIDTH, EQUAL, 8),
                                    text(adate) | size(WIDTH, EQUAL, 18),
                                    text(docname) | size(WIDTH, EQUAL, 18),
                                    text(status) | size(WIDTH, EQUAL, 12),
                                    text(diag) | size(WIDTH, EQUAL, 30)
                                    }) | border);
                            }

                            delete histRes;
                            delete histStmt;

                            if (!any) rows.push_back(text("No history records found.") | dim | center);
                        }
                        catch (sql::SQLException& e) {
                            rows.clear();
                            rows.push_back(text(string("DB error: ") + e.what()) | color(Color::Red));
                        }

                        // show scrollable list with back button
                        int scroll_pos = 0;
                        auto rows_renderer = Renderer([&] {
                            Elements visible;
                            int max_visible = 12;
                            int start = max(0, scroll_pos);
                            int end = min((int)rows.size(), start + max_visible);
                            for (int i = start; i < end; ++i) visible.push_back(rows[i]);
                            return vbox(visible) | borderRounded | center;
                            });

                        auto scroll_ui = CatchEvent(rows_renderer, [&](Event e) {
                            if (e == Event::ArrowDown && scroll_pos + 1 < (int)rows.size() - 12) { ++scroll_pos; return true; }
                            if (e == Event::ArrowUp && scroll_pos > 0) { --scroll_pos; return true; }
                            if (e == Event::Escape) { screen.ExitLoopClosure()(); return true; }
                            return false;
                            });

                        auto back_btn = Button("⬅ Back", [&] { screen.ExitLoopClosure()(); });
                        auto layout = Renderer(back_btn, [&] {
                            return vbox({
                                text("🕘 Health Record History") | bold | color(Color::Cyan) | center,
                                separator(),
                                scroll_ui->Render(),
                                separator(),
                                back_btn->Render() | center,
                                text("Use ↑↓ to scroll | ESC or Back to return") | dim | center
                                }) | border | center;
                            });

                        auto ui = CatchEvent(layout, [&](Event e) {
                            if (e == Event::Escape) { screen.ExitLoopClosure()(); return true; }
                            return false;
                            });

                        screen.Loop(ui);
                        break;
                    }
                    case 2: { // Add Diagnosis (form)
                        string diagnosis;
                        bool saved = false;
                        auto id_input = Input(&diagnosis, "Enter diagnosis / health record");

                        auto save_btn = Button("💾 Save", [&] {
                            if (diagnosis.empty()) { showMessage("⚠️ Empty", "Diagnosis cannot be empty.", Color::Yellow); return; }
                            try {
                                sql::PreparedStatement* upd = con->prepareStatement(
                                    "UPDATE appointments SET diagnosis=? WHERE appointment_id=?"
                                );
                                upd->setString(1, diagnosis);
                                upd->setInt(2, apptID);
                                upd->executeUpdate();
                                delete upd;
                                saved = true;
                                showMessage("✅ Saved", "Diagnosis saved successfully.", Color::Green);
                            }
                            catch (sql::SQLException& e) {
                                showMessage("❌ Error", e.what(), Color::Red);
                            }
                            });

                        auto cancel_btn = Button("❌ Cancel", [&] { screen.ExitLoopClosure()(); });

                        auto container = Container::Vertical({
                            id_input,
                            Container::Horizontal({ save_btn, cancel_btn })
                            });

                        auto renderer2 = Renderer(container, [&] {
                            return vbox({
                                text("✏️ Add Diagnosis / Health Record") | bold | color(Color::Yellow) | center,
                                separator(),
                                hbox(text("Diagnosis: "), id_input->Render()) | center,
                                separator(),
                                hbox(save_btn->Render(), text("   "), cancel_btn->Render()) | center,
                                text("Press ENTER on Save or ESC to cancel") | dim | center
                                }) | borderRounded | center;
                            });

                        auto ui2 = CatchEvent(renderer2, [&](Event e) {
                            if (e == Event::Escape) { screen.ExitLoopClosure()(); return true; }
                            return false;
                            });

                        screen.Loop(ui2); // return when save or cancel pressed

                        if (saved) {
                            // refresh local variable
                            appt_diagnosis = diagnosis;
                        }
                        break;
                    }
                    case 3: { // Add Prescription & Complete
                        // 1) show medicines table (non-editable)
                        vector<Element> med_rows;
                        try {
                            sql::Statement* stmt = con->createStatement();
                            sql::ResultSet* meds = stmt->executeQuery("SELECT medicine_id, name, stock, price FROM medicines");

                            med_rows.push_back(hbox({
                                text("ID") | bold | size(WIDTH, EQUAL, 6),
                                text("Name") | bold | size(WIDTH, EQUAL, 25),
                                text("Stock") | bold | size(WIDTH, EQUAL, 8),
                                text("Price") | bold | size(WIDTH, EQUAL, 12)
                                }) | bgcolor(Color::DarkCyan) | color(Color::White));

                            while (meds->next()) {
                                med_rows.push_back(hbox({
                                    text(to_string(meds->getInt("medicine_id"))) | size(WIDTH, EQUAL, 6),
                                    text(meds->getString("name").asStdString()) | size(WIDTH, EQUAL, 25),
                                    text(to_string(meds->getInt("stock"))) | size(WIDTH, EQUAL, 8),
                                    text(to_string(meds->getDouble("price"))) | size(WIDTH, EQUAL, 12)
                                    }) | border);
                            }
                            delete meds;
                            delete stmt;
                        }
                        catch (sql::SQLException& e) {
                            showMessage("❌ Error", e.what(), Color::Red);
                            break;
                        }

                        // Prescription builder data
                        vector<pair<int, int>> prescription_items; // (medID, qty)
                        bool finished_prescribing = false;
                        while (!finished_prescribing) {
                            // show meds and form to add one item
                            string medid_str, qty_str;
                            bool added_item = false;

                            auto med_screen = ScreenInteractive::TerminalOutput();

                            auto med_id_input = Input(&medid_str, "Medicine ID");
                            auto qty_input = Input(&qty_str, "Quantity");

                            auto add_btn = Button("➕ Add Item", [&] {
                                if (medid_str.empty() || qty_str.empty()) {
                                    showMessage("⚠️ Missing", "Please enter both medicine ID and quantity.", Color::Yellow);
                                    return;
                                }
                                // validate integers
                                try {
                                    int mid = stoi(medid_str);
                                    int q = stoi(qty_str);
                                    if (q <= 0) { showMessage("⚠️ Invalid", "Quantity must be > 0.", Color::Yellow); return; }
                                    prescription_items.emplace_back(mid, q);
                                    added_item = true;
                                    med_screen.ExitLoopClosure()();
                                }
                                catch (...) {
                                    showMessage("⚠️ Invalid", "Please enter numeric values.", Color::Yellow);
                                }
                                });

                            auto done_btn = Button("✅ Done", [&] {
                                finished_prescribing = true;
                                med_screen.ExitLoopClosure()();
                                });

                            auto cancel_btn = Button("❌ Cancel", [&] {
                                // cancel entire prescription flow
                                prescription_items.clear();
                                finished_prescribing = true;
                                med_screen.ExitLoopClosure()();
                                });

                            // Render layout
                            auto med_renderer = Renderer(Container::Vertical({
                                med_id_input, qty_input, Container::Horizontal({ add_btn, done_btn, cancel_btn })
                                }), [&] {
                                    return vbox({
                                        text("💊 Available Medicines") | bold | color(Color::Cyan) | center,
                                        separator(),
                                        vbox(med_rows) | borderRounded | center | flex,
                                        separator(),
                                        hbox(text("Medicine ID: "), med_id_input->Render()) | center,
                                        hbox(text("Quantity:    "), qty_input->Render()) | center,
                                        separator(),
                                        hbox(add_btn->Render(), text("   "), done_btn->Render(), text("   "), cancel_btn->Render()) | center,
                                        text("Add items one-by-one. Click Done when finished.") | dim | center
                                        }) | borderRounded | center;
                                });

                            auto med_ui = CatchEvent(med_renderer, [&](Event e) {
                                if (e == Event::Escape) {
                                    // treat ESC as cancel
                                    prescription_items.clear();
                                    finished_prescribing = true;
                                    med_screen.ExitLoopClosure()();
                                    return true;
                                }
                                return false;
                                });

                            med_screen.Loop(med_ui);

                            if (!prescription_items.empty() && added_item) {
                                // show a small confirmation
                                ostringstream ss; ss << "Added " << prescription_items.back().second << " x medID " << prescription_items.back().first;
                                showMessage("Added item", ss.str(), Color::Green);
                            }
                        } // end prescription loop

                        if (prescription_items.empty()) {
                            showMessage("ℹ️ No Items", "No prescription items were added.", Color::Yellow);
                            break;
                        }

                        // confirm before committing: show summary
                        ostringstream summ;
                        double totalCost = 0.0;
                        for (auto& it : prescription_items) {
                            // lookup med name and price
                            try {
                                sql::PreparedStatement* ps = con->prepareStatement(
                                    "SELECT name, price, stock FROM medicines WHERE medicine_id=?"
                                );
                                ps->setInt(1, it.first);
                                sql::ResultSet* r = ps->executeQuery();
                                if (!r->next()) {
                                    delete r; delete ps;
                                    showMessage("❌ Error", "Medicine ID " + to_string(it.first) + " not found. Aborting.", Color::Red);
                                    prescription_items.clear();
                                    break;
                                }
                                string mname = r->getString("name").asStdString();
                                double price = r->getDouble("price");
                                int stock = r->getInt("stock");
                                if (it.second > stock) {
                                    delete r; delete ps;
                                    showMessage("❌ Insufficient Stock", "Not enough stock for " + mname, Color::Red);
                                    prescription_items.clear();
                                    break;
                                }
                                double subtotal = price * it.second;
                                totalCost += subtotal;
                                summ << mname << " x" << it.second << " -> RM " << fixed << setprecision(2) << subtotal << "\n";
                                delete r; delete ps;
                            }
                            catch (sql::SQLException& e) {
                                showMessage("❌ Error", e.what(), Color::Red);
                                prescription_items.clear();
                                break;
                            }
                        }

                        if (prescription_items.empty()) break; // aborted due to error

                        summ << "\nTotal medicine cost: RM " << fixed << setprecision(2) << totalCost;

                        // confirmation popup
                        bool confirmed = false;
                        {
                            auto confirm_screen = ScreenInteractive::TerminalOutput();
                            auto yes = Button("✅ Confirm & Complete", [&] { confirmed = true; confirm_screen.ExitLoopClosure()(); });
                            auto no = Button("❌ Cancel", [&] { confirm_screen.ExitLoopClosure()(); });

                            auto summary_renderer = [&] {
                                std::vector<Element> lines;
                                std::istringstream iss(summ.str());
                                std::string line;

                                while (std::getline(iss, line)) {
                                    lines.push_back(text(line) | center);
                                }

                                return vbox(lines);
                                };

                            auto rendererC = Renderer(Container::Horizontal({ yes, no }), [&] {
                                return vbox({
                                    text("🧾 Prescription Summary") | bold | center,
                                    separator(),
                                    summary_renderer(),
                                    separator(),
                                    hbox(yes->Render(), text("   "), no->Render()) | center
                                    }) | borderRounded | center;
                                });


                            auto uiC = CatchEvent(rendererC, [&](Event e) {
                                if (e == Event::Escape) { confirm_screen.ExitLoopClosure()(); return true; }
                                return false;
                                });

                            confirm_screen.Loop(uiC);
                        }

                        if (!confirmed) {
                            showMessage("🟡 Cancelled", "Prescription cancelled by user.", Color::Yellow);
                            break;
                        }

                        // Commit: insert prescriptions, update stock, log, update appointment status, create billing
                        try {
                            con->setSchema(con->getSchema()); // no-op but keeps consistent

                            // For each item: insert into prescriptions, decrement stock, log
                            for (auto& it : prescription_items) {
                                int mid = it.first;
                                int qty = it.second;

                                sql::PreparedStatement* insPres = con->prepareStatement(
                                    "INSERT INTO prescriptions (appointment_id, medicine_id, quantity) VALUES (?, ?, ?)"
                                );
                                insPres->setInt(1, apptID);
                                insPres->setInt(2, mid);
                                insPres->setInt(3, qty);
                                insPres->executeUpdate();
                                delete insPres;

                                // get old stock
                                sql::PreparedStatement* stockStmt = con->prepareStatement(
                                    "SELECT stock FROM medicines WHERE medicine_id=?"
                                );
                                stockStmt->setInt(1, mid);
                                sql::ResultSet* stockRes = stockStmt->executeQuery();
                                int oldStock = 0;
                                if (stockRes->next()) oldStock = stockRes->getInt("stock");
                                delete stockRes;
                                delete stockStmt;

                                sql::PreparedStatement* decStmt = con->prepareStatement(
                                    "UPDATE medicines SET stock = stock - ? WHERE medicine_id=?"
                                );
                                decStmt->setInt(1, qty);
                                decStmt->setInt(2, mid);
                                decStmt->executeUpdate();
                                delete decStmt;

                                // log change
                                sql::PreparedStatement* logStmt = con->prepareStatement(
                                    "INSERT INTO medicine_log (medicine_id, updated_by, updated_field, old_value, new_value) VALUES (?, ?, 'stock', ?, ?)"
                                );
                                logStmt->setInt(1, mid);
                                logStmt->setInt(2, doctorID);
                                logStmt->setString(3, to_string(oldStock));
                                logStmt->setString(4, to_string(oldStock - qty));
                                logStmt->executeUpdate();
                                delete logStmt;
                            }

                            // mark appointment completed and approved_by
                            sql::PreparedStatement* upd = con->prepareStatement(
                                "UPDATE appointments SET status='Completed', approved_by=?, completed_at=NOW(), diagnosis=? WHERE appointment_id=?"
                            );
                            upd->setInt(1, doctorID);
                            upd->setString(2, appt_diagnosis == "-" ? string("") : appt_diagnosis);
                            upd->setInt(3, apptID);
                            upd->executeUpdate();
                            delete upd;

                            // create billing record (medicine total only, consult fee can be added by billing create flow if needed)
                            sql::PreparedStatement* billInsert = con->prepareStatement(
                                "INSERT INTO billing (appointment_id, patient_id, total_amount, payment_status, created_at, updated_by) "
                                "SELECT ?, a.patient_id, ?, 'Pending', NOW(), ? FROM appointments a WHERE a.appointment_id=?"
                            );
                            billInsert->setInt(1, apptID);
                            billInsert->setDouble(2, totalCost);
                            billInsert->setInt(3, doctorID);
                            billInsert->setInt(4, apptID);
                            billInsert->executeUpdate();
                            delete billInsert;

                            showMessage("✅ Completed", "Appointment completed and prescriptions saved.", Color::Green);

                            // After completion, remove the appointment from the local list so UI updates.
                            // Rebuild appointment list outside (break to outer loop to refresh)
                            return;
                        }
                        catch (sql::SQLException& e) {
                            showMessage("❌ DB Error", e.what(), Color::Red);
                            break;
                        }
                        break;
                    }
                    case 4: // Back
                        leave_detail = true;
                        break;
                    default:
                        break;
                    } // switch action
                } // while !leave_detail
                };

            // call the detail screen
            makeAppointmentDetailScreen(apptID);

            // After detail returns we should refresh all appointments (re-query)
            // Rebuild appt_ids and appt_display
            appt_ids.clear();
            appt_display.clear();
            sql::PreparedStatement* pstmt2 = con->prepareStatement(
                "SELECT a.appointment_id, p.name, a.appointment_date, a.status "
                "FROM appointments a "
                "JOIN patients p ON a.patient_id = p.patient_id "
                "WHERE a.doctor_id = ? AND a.status IN ('Waiting','In Progress') "
                "ORDER BY a.appointment_date"
            );
            pstmt2->setInt(1, doctorID);
            sql::ResultSet* res2 = pstmt2->executeQuery();
            while (res2->next()) {
                int id = res2->getInt("appointment_id");
                string patient = res2->getString("name").asStdString();
                string date = res2->getString("appointment_date").asStdString();
                string status = res2->getString("status").asStdString();
                ostringstream ss; ss << setw(6) << id << " | " << left << setw(25) << patient << " | " << setw(12) << date << " | " << status;
                appt_ids.push_back(id);
                appt_display.push_back(ss.str());
            }
            delete res2;
            delete pstmt2;

            if (appt_ids.empty()) {
                showMessage("ℹ️ Done", "No more pending appointments.", Color::Yellow);
                return;
            }

            // rebind menu to new vector
            selected = min(selected, (int)appt_display.size() - 1);
            menu = Menu(&appt_display, &selected);
        } // while not exit_main_menu
    }
    catch (sql::SQLException& e) {
        showMessage("❌ SQL Error", e.what(), Color::Red);
        return;
    }
}