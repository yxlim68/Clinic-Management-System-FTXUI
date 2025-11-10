#include "appointment.h"
#include "formatting/input_validation.h"
#include "formatting/format_utils.h"
#include <cppconn/prepared_statement.h>
#include <cppconn/resultset.h>
#include <iostream>
#include <iomanip>
#include <vector>

// ============================================================
//  STAFF: Register or Update Patient, then Make Appointment
// ============================================================
void handlePatientAppointment(sql::Connection* con, int staffID) {
    string ic, name, phone, gender, address, patient_type;
    int age, patientID = 0;

    printDivider('=');
    printCenteredLine("PATIENT REGISTRATION / APPOINTMENT");
    printDivider('=');

    ic = getValidatedIC();
    cin.ignore();

    try {
        sql::PreparedStatement* pstmt = con->prepareStatement(
            "SELECT * FROM patients WHERE ic_number=?"
        );
        pstmt->setString(1, ic);
        sql::ResultSet* res = pstmt->executeQuery();

        // ================== EXISTING PATIENT ==================
        if (res->next()) {
            patientID = res->getInt("patient_id");

            printDivider('-');
            printCenteredLine("EXISTING PATIENT FOUND");
            printDivider('-');

            string header = formatRow({
                {"Name", 20}, {"IC/Passport", 20}, {"Age", 6},
                {"Gender", 10}, {"Phone", 15}
                });
            printCenteredLine(header);

            string row = formatRow({
                {res->getString("name"), 20},
                {res->getString("ic_number"), 20},
                {to_string(res->getInt("age")), 6},
                {res->getString("gender"), 10},
                {res->getString("phone"), 15}
                });
            printCenteredLine(row);

            char updateChoice;
            printCenteredInputLine("Do you want to update patient details? (y/n): ");
            cin >> updateChoice;
            cin.ignore();

            if (tolower(updateChoice) == 'y') {
                bool done = false;
                while (!done) {
                    printDivider('-');
                    printCenteredLine("UPDATE PATIENT DETAILS");
                    printDivider('-');
                    printCenteredLine("1. Name\n2. IC/Passport\n3. Age\n4. Gender\n5. Phone\n6. Address\n7. Patient Type\n8. Remark\n9. Done\n");
                    printCenteredInputLine("Enter choice: ");
                    int choice;
                    cin >> choice;
                    cin.ignore();

                    string field, newValue;
                    int newAge = 0;

                    switch (choice) {
                    case 1: field = "name"; newValue = getValidatedString("Enter New Name: ", 3); break;
                    case 2: field = "ic_number"; newValue = getValidatedIC(); break;
                    case 3: field = "age"; newAge = getValidatedInt("Enter New Age: ", 1); break;
                    case 4: field = "gender"; newValue = getValidatedGender(); break;
                    case 5: field = "phone"; newValue = getValidatedPhone(); break;
                    case 6: field = "address"; newValue = getValidatedString("Enter New Address: ", 5); break;
                    case 7: field = "patient_type"; newValue = getValidatedPatientType(); break;
                    case 8: field = "remark"; newValue = getValidatedString("Enter Remark: ", 3); break;
                    case 9: done = true; continue;
                    default: printCenteredLine("Invalid option!"); continue;
                    }

                    string sqlQuery = "UPDATE patients SET " + field + "=? WHERE patient_id=?";
                    sql::PreparedStatement* updateStmt = con->prepareStatement(sqlQuery);
                    if (field == "age")
                        updateStmt->setInt(1, newAge);
                    else
                        updateStmt->setString(1, newValue);
                    updateStmt->setInt(2, patientID);
                    updateStmt->executeUpdate();
                    delete updateStmt;

                    printColoredCenter("Updated successfully!\n", "green");
                }
            }
        }

        // ================== NEW PATIENT ==================
        else {
            printColoredCenter("Patient not found. Registering new patient...\n", "yellow");

            name = getValidatedString("Enter Full Name: ", 3);
            age = getValidatedInt("Enter Age: ", 1);
            gender = getValidatedGender();
            phone = getValidatedPhone();
            address = getValidatedString("Enter Address: ", 5);
            patient_type = getValidatedPatientType();

            sql::PreparedStatement* insertStmt = con->prepareStatement(
                "INSERT INTO patients (ic_number, name, age, gender, phone, address, patient_type) "
                "VALUES (?, ?, ?, ?, ?, ?, ?)"
            );
            insertStmt->setString(1, ic);
            insertStmt->setString(2, name);
            insertStmt->setInt(3, age);
            insertStmt->setString(4, gender);
            insertStmt->setString(5, phone);
            insertStmt->setString(6, address);
            insertStmt->setString(7, patient_type);
            insertStmt->executeUpdate();
            delete insertStmt;

            printColoredCenter("New patient registered successfully!\n", "green");

            sql::Statement* stmt = con->createStatement();
            sql::ResultSet* rs = stmt->executeQuery("SELECT LAST_INSERT_ID() AS last_id");
            if (rs->next()) patientID = rs->getInt("last_id");
            delete rs;
            delete stmt;
        }

        delete res;
        delete pstmt;

        // ================== CREATE APPOINTMENT ==================
        char appointChoice;
        printCenteredInputLine("Do you want to make an appointment for this patient? (y/n): ");
        cin >> appointChoice;
        if (tolower(appointChoice) != 'y') return;

        printDivider('=');
        printCenteredLine("AVAILABLE DOCTORS");
        printDivider('=');

        sql::Statement* stmt = con->createStatement();
        sql::ResultSet* doctorList = stmt->executeQuery("SELECT doctor_id, name, specialty FROM doctors");

        string header_patient = formatRow({
            {"Doctor ID", 10}, {"Name", 25}, {"Specialty", 25}
            });
        printCenteredLine(header_patient);
        printDivider('-');

        while (doctorList->next()) {
            string row_patient = formatRow({
                {to_string(doctorList->getInt("doctor_id")), 10},
                {doctorList->getString("name"), 25},
                {doctorList->getString("specialty"), 25}
                });
            printCenteredLine(row_patient);
        }
        delete doctorList;
        delete stmt;

        int doctorID;
        printCenteredInputLine("Enter Doctor ID to assign: ");
        cin >> doctorID;
        cin.ignore();

        string date = getValidatedString("Enter Appointment Date (YYYY-MM-DD): ", 10);

        sql::PreparedStatement* appointStmt = con->prepareStatement(
            "INSERT INTO appointments (patient_id, doctor_id, appointment_date, status, created_by) "
            "VALUES (?, ?, ?, 'Waiting', ?)"
        );
        appointStmt->setInt(1, patientID);
        appointStmt->setInt(2, doctorID);
        appointStmt->setString(3, date);
        appointStmt->setInt(4, staffID);
        appointStmt->executeUpdate();
        delete appointStmt;

        printColoredCenter("Appointment successfully created and waiting for approval.\n", "blue");
    }
    catch (sql::SQLException& e) {
        cerr << "Database error: " << e.what() << endl;
    }
}

// ============================================================
//  ADMIN / OWNER: View All Appointments (Colored + Centered)
// ============================================================
void viewAllAppointments(sql::Connection* con) {
    auto screen = ftxui::ScreenInteractive::TerminalOutput();
    vector<vector<string>> rows;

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
        rows.push_back({ "ApptID", "Patient", "Doctor", "Date", "Status", "Diagnosis", "Prescription" });

        while (res->next()) {
            string prescription = res->isNull("prescription_list") ? "-" : res->getString("prescription_list").asStdString();
            string diagnosis = res->isNull("diagnosis") ? "-" : res->getString("diagnosis").asStdString();

            rows.push_back({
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

    if (rows.size() <= 1) {
        showMessage("ℹ️ Info", "No appointments found.", ftxui::Color::Yellow);
        return;
    }

    // Column widths
    vector<int> col_widths = { 8, 20, 20, 15, 15, 20, 75 };

    ftxui::Elements table_elements;
    for (size_t i = 0; i < rows.size(); ++i) {
        ftxui::Elements cols;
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
            ftxui::text("📅 ALL APPOINTMENTS") | ftxui::bold | ftxui::color(ftxui::Color::Cyan) | ftxui::center,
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



void viewAppointmentsAndManage(sql::Connection* con, int userID) {
    try {
        // ================= Get Doctor ID =================
        sql::PreparedStatement* docStmt = con->prepareStatement(
            "SELECT doctor_id FROM doctors WHERE user_id=?"
        );
        docStmt->setInt(1, userID);
        sql::ResultSet* docRes = docStmt->executeQuery();

        int doctorID = 0;
        if (docRes->next()) doctorID = docRes->getInt("doctor_id");
        delete docRes;
        delete docStmt;

        printDivider('=');
        printCenteredLine("DOCTOR: VIEW & MANAGE APPOINTMENTS");
        printDivider('=');

        // ================= Load Appointments =================
        sql::PreparedStatement* pstmt = con->prepareStatement(
            "SELECT a.appointment_id, p.name, a.appointment_date, a.status "
            "FROM appointments a "
            "JOIN patients p ON a.patient_id = p.patient_id "
            "WHERE a.doctor_id = ? AND a.status IN ('Waiting','In Progress') "
            "ORDER BY a.appointment_date"
        );
        pstmt->setInt(1, doctorID);
        sql::ResultSet* res = pstmt->executeQuery();

        vector<string> tableRows;
        tableRows.push_back(formatRow({ {"ID",6},{"Patient",20},{"Date",20},{"Status",12} }));
        tableRows.push_back(string(60, '-'));

        vector<int> apptIDs;
        while (res->next()) {
            ostringstream row;
            row << left << setw(6) << res->getInt("appointment_id")
                << setw(20) << res->getString("name")
                << setw(20) << res->getString("appointment_date");

            string status = res->getString("status");
            ostringstream statusStream;
            if (status == "Waiting") setColor("red");
            else if (status == "Completed") setColor("blue");
            else if (status == "Approved" || status == "Paid") setColor("green");
            else if (status == "Cancelled") setColor("yellow");
            else resetColor();

            statusStream << left << setw(12) << status;
            resetColor();

            row << statusStream.str();
            tableRows.push_back(row.str());

            apptIDs.push_back(res->getInt("appointment_id"));
        }

        if (apptIDs.empty()) {
            printColoredCenter("No appointments available.\n", "yellow");
            delete res;
            delete pstmt;
            return;
        }

        printDivider('-');
        // Center the entire appointment table
        for (const auto& row : tableRows) printCenteredLine(row);
        printDivider('-');

        // ================= Select Appointment =================
        int apptID;
        printCenteredInputLine("Enter Appointment ID to view/manage (0 to cancel): ");
        cin >> apptID;
        cin.ignore();
        if (apptID == 0) return;

        // ================= Patient Details =================
        sql::PreparedStatement* infoStmt = con->prepareStatement(
            "SELECT p.* FROM patients p "
            "JOIN appointments a ON p.patient_id = a.patient_id "
            "WHERE a.appointment_id = ?"
        );
        infoStmt->setInt(1, apptID);
        sql::ResultSet* infoRes = infoStmt->executeQuery();

        if (infoRes->next()) {
            printDivider('=');
            printCenteredLine("PATIENT DETAILS");
            printDivider('-');

            ostringstream details;
            details << "Name        : " << infoRes->getString("name") << endl
                    << "IC Number   : " << infoRes->getString("ic_number") << endl
                    << "Age         : " << infoRes->getInt("age") << endl
                    << "Gender      : " << infoRes->getString("gender") << endl
                    << "Phone       : " << infoRes->getString("phone") << endl
                    << "Address     : " << infoRes->getString("address") << endl
                    << "Type        : " << infoRes->getString("patient_type") << endl
                    << "Remark      : " << infoRes->getString("remark") << endl;

            printCenteredBlock(details.str());
        }
        delete infoRes;
        delete infoStmt;

        // ================= Manage Appointment Menu =================
        bool exitMenu = false;
        while (!exitMenu) {
            printDivider('=');
            printCenteredLine("MANAGE APPOINTMENT #" + to_string(apptID));
            printDivider('-');
            printCenteredLine("1. View Patient Health Record History");
            printCenteredLine("2. Add Diagnosis / Health Record");
            printCenteredLine("3. Add Prescription & Complete Appointment");
            printCenteredLine("4. Back");
            printCenteredInputLine("Enter choice: ");

            int choice;
            cin >> choice;
            cin.ignore();

            switch (choice) {
            case 1: {
                try {
                    sql::PreparedStatement* histStmt = con->prepareStatement(
                        "SELECT a.appointment_id, a.appointment_date, a.status, "
                        "a.diagnosis, d.name AS doctor_name "
                        "FROM appointments a "
                        "JOIN doctors d ON a.doctor_id = d.doctor_id "
                        "WHERE a.patient_id = (SELECT patient_id FROM appointments WHERE appointment_id=?) "
                        "ORDER BY a.appointment_date DESC"
                    );
                    histStmt->setInt(1, apptID);
                    sql::ResultSet* histRes = histStmt->executeQuery();

                    printDivider('=');
                    printCenteredLine("HEALTH RECORD HISTORY");
                    printDivider('-');

                    vector<string> histRows;
                    histRows.push_back(formatRow({
                        {"ApptID",6},{"Date",15},{"Doctor",15},{"Status",12},{"Diagnosis",25},{"Prescription",35}
                        }));
                    histRows.push_back(string(100, '-'));

                    bool found = false;

                    while (histRes->next()) {
                        found = true;

                        int appointmentID = histRes->getInt("appointment_id");
                        string expandedPrescription = "";

                        // 🔹 Fetch all medicine details for this appointment
                        sql::PreparedStatement* presStmt = con->prepareStatement(
                            "SELECT m.name, p.quantity "
                            "FROM prescriptions p "
                            "JOIN medicines m ON p.medicine_id = m.medicine_id "
                            "WHERE p.appointment_id = ?"
                        );
                        presStmt->setInt(1, appointmentID);
                        sql::ResultSet* presRes = presStmt->executeQuery();

                        while (presRes->next()) {
                            expandedPrescription += presRes->getString("name") + " x" + to_string(presRes->getInt("quantity")) + ", ";
                        }

                        delete presRes;
                        delete presStmt;

                        if (!expandedPrescription.empty())
                            expandedPrescription.erase(expandedPrescription.size() - 2); // remove last comma and space

                        ostringstream row;
                        row << left << setw(6) << appointmentID
                            << setw(15) << histRes->getString("appointment_date")
                            << setw(15) << histRes->getString("doctor_name")
                            << setw(12) << histRes->getString("status")
                            << setw(25) << (histRes->isNull("diagnosis") ? "-" : histRes->getString("diagnosis"))
                            << setw(35) << (expandedPrescription.empty() ? "-" : expandedPrescription);

                        histRows.push_back(row.str());
                    }

                    if (!found)
                        printColoredCenter("No previous health records found.\n", "yellow");
                    else
                        for (const auto& row : histRows) printCenteredLine(row);

                    delete histRes;
                    delete histStmt;
                }
                catch (sql::SQLException& e) {
                    cerr << "Database error: " << e.what() << endl;
                }
                break;
            }

            case 2: {
                string diagnosis;
                printCenteredInputLine("Enter Diagnosis / Health Record: ");
                getline(cin, diagnosis);

                sql::PreparedStatement* upd = con->prepareStatement(
                    "UPDATE appointments SET diagnosis=? WHERE appointment_id=?"
                );
                upd->setString(1, diagnosis);
                upd->setInt(2, apptID);
                upd->executeUpdate();
                delete upd;

                printColoredCenter("Diagnosis saved successfully.\n", "green");
                break;
            }

            case 3: {
                try {
                    // Display available medicines
                    sql::Statement* stmt = con->createStatement();
                    sql::ResultSet* meds = stmt->executeQuery(
                        "SELECT medicine_id, name, price, stock FROM medicines"
                    );

                    printDivider('=');
                    printCenteredLine("AVAILABLE MEDICINES");
                    printDivider('-');

                    string header_medicines = formatRow({
                        {"ID", 10}, {"Name", 25}, {"Stock", 10}, {"Price (RM)", 12}
                        });
                    printCenteredLine(header_medicines);
                    printDivider('-');

                    while (meds->next()) {
                        string row_medicines = formatRow({
                            {to_string(meds->getInt("medicine_id")), 10},
                            {meds->getString("name").asStdString(), 25},
                            {to_string(meds->getInt("stock")), 10},
                            {to_string(meds->getDouble("price")), 12}
                            });
                        printCenteredLine(row_medicines);
                    }
                    delete meds;
                    delete stmt;

                    // Variables to store prescription and totals
                    double totalCost = 0.0;
                    vector<string> summaryRows;
                    char addMore = 'y';

                    while (tolower(addMore) == 'y') {
                        int medID, qty;
                        printCenteredInputLine("Enter Medicine ID: ");
                        cin >> medID;
                        printCenteredInputLine("Enter Quantity: ");
                        cin >> qty;

                        sql::PreparedStatement* priceStmt = con->prepareStatement(
                            "SELECT name, price, stock FROM medicines WHERE medicine_id=?"
                        );
                        priceStmt->setInt(1, medID);
                        sql::ResultSet* priceRes = priceStmt->executeQuery();

                        if (priceRes->next()) {
                            string medName = priceRes->getString("name");
                            double price = priceRes->getDouble("price");
                            int currentStock = priceRes->getInt("stock");

                            if (qty > currentStock) {
                                printColoredCenter("Not enough stock available!\n", "red");
                            }
                            else {
                                double subtotal = price * qty;
                                totalCost += subtotal;

                                // 🩺 Insert prescription detail
                                sql::PreparedStatement* presStmt = con->prepareStatement(
                                    "INSERT INTO prescriptions (appointment_id, medicine_id, quantity) VALUES (?, ?, ?)"
                                );
                                presStmt->setInt(1, apptID);
                                presStmt->setInt(2, medID);
                                presStmt->setInt(3, qty);
                                presStmt->executeUpdate();
                                delete presStmt;

                                // 💊 Update medicine stock
                                sql::PreparedStatement* updateStock = con->prepareStatement(
                                    "UPDATE medicines SET stock = stock - ? WHERE medicine_id = ?"
                                );
                                updateStock->setInt(1, qty);
                                updateStock->setInt(2, medID);
                                updateStock->executeUpdate();
                                delete updateStock;

                                // 🧾 Log stock change
                                sql::PreparedStatement* logStmt = con->prepareStatement(
                                    "INSERT INTO medicine_log (medicine_id, updated_by, updated_field, old_value, new_value) VALUES (?, ?, 'stock', ?, ?)"
                                );
                                logStmt->setInt(1, medID);
                                logStmt->setInt(2, doctorID);
                                logStmt->setInt(3, currentStock);
                                logStmt->setInt(4, currentStock - qty);
                                logStmt->executeUpdate();
                                delete logStmt;

                                // Add to summary
                                ostringstream line;
                                line << medName << " x" << qty << "  → RM " << fixed << setprecision(2) << subtotal;
                                summaryRows.push_back(line.str());

                                printColoredCenter("Added: ", "green");
                                printCenteredLine(line.str());
                            }
                        }
                        else {
                            printColoredCenter("Invalid Medicine ID!\n", "red");
                        }

                        delete priceRes;
                        delete priceStmt;

                        printCenteredInputLine("Add another medicine? (y/n): ");
                        cin >> addMore;
                    }

                    // 🧮 Show summary
                    printDivider('=');
                    printCenteredLine("Prescription Summary");
                    printDivider('-');
                    for (auto& line : summaryRows) printCenteredLine(line);
                    printDivider('-');

                    ostringstream totalLine;
                    totalLine << "Total Medicine Cost: RM " << fixed << setprecision(2) << totalCost;
                    printCenteredLine(totalLine.str());

                    char confirm;
                    printCenteredInputLine("Confirm to complete appointment? (y/n): ");
                    cin >> confirm;

                    if (tolower(confirm) == 'y') {
                        // ✅ Mark appointment as completed
                        sql::PreparedStatement* upd = con->prepareStatement(
                            "UPDATE appointments SET status='Completed', approved_by=?, completed_at=NOW() WHERE appointment_id=?"
                        );
                        upd->setInt(1, doctorID);
                        upd->setInt(2, apptID);
                        upd->executeUpdate();
                        delete upd;

                        // ✅ Optional: store total cost in billing later
                        sql::PreparedStatement* billInsert = con->prepareStatement(
                            "INSERT INTO billing (appointment_id, total_amount, payment_status, created_at) VALUES (?, ?, 'Pending', NOW())"
                        );
                        billInsert->setInt(1, apptID);
                        billInsert->setDouble(2, totalCost);
                        billInsert->executeUpdate();
                        delete billInsert;

                        printColoredCenter("Appointment completed and prescription saved successfully!\n", "green");
                    }
                    else {
                        printColoredCenter("Prescription cancelled.\n", "yellow");
                    }

                }
                catch (sql::SQLException& e) {
                    cerr << "Database error: " << e.what() << endl;
                }
                break;
            }

            case 4:
                exitMenu = true;
                break;

            default:
                printColoredCenter("Invalid option.\n", "red");
            }
        }

        delete res;
        delete pstmt;
    }
    catch (sql::SQLException& e) {
        cerr << "Database error: " << e.what() << endl;
    }
}