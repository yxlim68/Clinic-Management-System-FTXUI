#include "login.h"
#include <iostream>
#include <cppconn/prepared_statement.h>
#include <cppconn/resultset.h>
#include <ftxui/component/screen_interactive.hpp>
#include <ftxui/component/component.hpp>
#include <ftxui/dom/elements.hpp>
#include "formatting/format_utils.h"
#include "formatting/input_validation.h"

using namespace ftxui;
using namespace std;
using namespace sql;

// =========================================================
// 🟦 Login Function with Mouse-Clickable Popup
// =========================================================
UserSession loginUser(sql::Connection* con) {
    UserSession session = { 0, "", "" };

    string username, password;
    bool submitted = false;
    bool exit_app = false;
    bool show_warning = false;
    string warning_message = "";

    auto screen = ScreenInteractive::Fullscreen();

    auto input_username = Input(&username, "Enter username");
    auto input_password = Input(&password, "Enter password", InputOption{ .password = true });

    // Main buttons
    auto login_button = Button(" 🔓 Login ", [&] {
        submitted = true;
        screen.ExitLoopClosure()();
     });

    auto exit_button = Button(" ❌ Exit ", [&] {
        exit_app = true;
        screen.ExitLoopClosure()();
     });

    // OK button for popup
    auto ok_button = Button(" OK ", [&] { 
        show_warning = false; 
        screen.ExitLoopClosure()();
     });

    // Core layout
    auto layout = Container::Vertical({
        input_username,
        input_password,
        Container::Horizontal({ login_button, exit_button }),
    });

    // Root container includes popup buttons too
    auto container = Container::Tab({}, 0);
    container->Add(layout);
    container->Add(ok_button);

    auto renderer = Renderer(container, [&] {
        auto base_ui =
            vbox({
                text("╔════════════════════════════════════════════════════════════╗") | color(Color::Blue),
                text("║               CLINIC MANAGEMENT SYSTEM                     ║") | bold | color(Color::Cyan),
                text("╚════════════════════════════════════════════════════════════╝") | color(Color::Blue),
                separator(),
                text("🔐 Please Log In") | bold | center,
                separator(),
                hbox(text("👤 Username:  "), input_username->Render()) | center,
                hbox(text("🔒 Password:  "), input_password->Render()) | center,
                separator(),
                hbox({ login_button->Render() | center, text("   "), exit_button->Render() | center }) | center,
                separator(),
                text("Use TAB or mouse to move, ENTER or click to select") | dim | center,
                }) | borderRounded | center;

        if (show_warning) {
            auto popup = vbox({
                text("⚠️ Login Failed") | bold | color(Color::Red),
                separator(),
                text(warning_message) | color(Color::Red),
                separator(),
                ok_button->Render() | center
                }) | border | bgcolor(Color::Black) | center;

            return dbox({
                base_ui,
                popup | clear_under | center,
                });
        }

        return base_ui;
        });

    // 🔹 Loop — now fully mouse & keyboard interactive
    screen.Loop(renderer);

    if (exit_app)
        exit(0);
    if (!submitted)
        return session;

    // =========================================================
    // Database Verification
    // =========================================================
    try {
        string hashedInput = hashPassword(password);
        sql::PreparedStatement* pstmt = con->prepareStatement(
            "SELECT user_id, username, role FROM users WHERE username=? AND password=?"
        );
        pstmt->setString(1, username);
        pstmt->setString(2, hashedInput);
        sql::ResultSet* res = pstmt->executeQuery();

        if (res->next()) {
            int userID = res->getInt("user_id");
            string role = res->getString("role");

            bool roleValid = true;

            // ===== ROLE VALIDATION =====
            if (role == "Staff") {
                sql::PreparedStatement* chk = con->prepareStatement(
                    "SELECT 1 FROM staffs WHERE user_id=?"
                );
                chk->setInt(1, userID);
                sql::ResultSet* r = chk->executeQuery();
                roleValid = r->next();
                delete r;
                delete chk;
            }
            else if (role == "Doctor") {
                sql::PreparedStatement* chk = con->prepareStatement(
                    "SELECT 1 FROM doctors WHERE user_id=?"
                );
                chk->setInt(1, userID);
                sql::ResultSet* r = chk->executeQuery();
                roleValid = r->next();
                delete r;
                delete chk;
            }

            // ===== RESULT =====
            if (!roleValid) {
                warning_message = "Account role mismatch.\nPlease contact administrator.";
                show_warning = true;
                screen.Loop(renderer);
            }
            else {
                session.userID = userID;
                session.username = res->getString("username");
                session.role = role;

                system("cls");

                printDivider('-');
                printCenteredLine("LOGIN SUCCESSFUL");
                cout << endl;
                printCenteredLine("Welcome, " + session.username + " (" + session.role + ")");
                printDivider('-');
            }
        }
        else {
            warning_message = "Invalid username or password.";
            show_warning = true;
            screen.Loop(renderer);
        }

        delete res;
        delete pstmt;
    }
    catch (sql::SQLException& e) {
        cerr << "Database error: " << e.what() << endl;
    }

    return session;
}
