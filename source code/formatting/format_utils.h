#ifndef FORMAT_UTILS_H
#define FORMAT_UTILS_H

#include <iostream>
#include <iomanip>
#include <sstream>
#include <string>

#ifdef _WIN32
#include <windows.h>
#else
#include <sys/ioctl.h>
#include <unistd.h>
#endif
using namespace std;

// ============================================================
//  Get Console Width (Auto-adjust for Windows/Linux)
// ============================================================
inline int getConsoleWidth() {
#ifdef _WIN32
    CONSOLE_SCREEN_BUFFER_INFO csbi;
    int width = 100;
    if (GetConsoleScreenBufferInfo(GetStdHandle(STD_OUTPUT_HANDLE), &csbi))
        width = csbi.srWindow.Right - csbi.srWindow.Left + 1;
    return width;
#else
    struct winsize w;
    ioctl(STDOUT_FILENO, TIOCGWINSZ, &w);
    return (w.ws_col > 0) ? w.ws_col : 100;
#endif
}

// ============================================================
//  Print a Centered Line of Text
// ============================================================
inline void printCenteredLine(const string& text) {
    int width = getConsoleWidth();
    int pad = (width - static_cast<int>(text.length())) / 2;
    if (pad > 0) cout << string(pad, ' ');
    cout << text << endl;
}

inline void printCenteredInputLine(const string& text) {
    int width = getConsoleWidth();
    int pad = (width - static_cast<int>(text.length())) / 2;
    if (pad > 0) cout << string(pad, ' ');
    cout << text;
}

// ============================================================
//  Print Multiline Text Centered
// ============================================================
inline void printCenteredBlock(const string& text) {
    int width = getConsoleWidth();
    stringstream ss(text);
    string line;

    // Determine padding for centering the block
    int blockPad = width / 2.5;

    while (getline(ss, line)) {
        if (line.empty()) { cout << endl; continue; }
        cout << string(blockPad, ' ') << line << endl;
    }
}

// ============================================================
//  Divider Line Across the Screen
// ============================================================
inline void printDivider(char ch = '=') {
    int width = getConsoleWidth();
    cout << string(width, ch) << endl;
}

// ============================================================
//  Convert Month Number → Short Name
// ============================================================
inline string getMonthName(int m) {
    const string names[] = { "Jan","Feb","Mar","Apr","May","Jun","Jul","Aug","Sep","Oct","Nov","Dec" };
    return (m >= 1 && m <= 12) ? names[m - 1] : "Unknown";
}

// ============================================================
//  Apply ANSI/Windows Color Codes
// ============================================================
inline void setColor(const string& color) {
#ifdef _WIN32
    HANDLE hConsole = GetStdHandle(STD_OUTPUT_HANDLE);
    if (color == "red") SetConsoleTextAttribute(hConsole, 12);
    else if (color == "green") SetConsoleTextAttribute(hConsole, 10);
    else if (color == "blue") SetConsoleTextAttribute(hConsole, 9);
    else if (color == "yellow") SetConsoleTextAttribute(hConsole, 14);
    else SetConsoleTextAttribute(hConsole, 7);
#else
    if (color == "red") cout << "\033[31m";
    else if (color == "green") cout << "\033[32m";
    else if (color == "blue") cout << "\033[34m";
    else if (color == "yellow") cout << "\033[33m";
    else cout << "\033[0m";
#endif
}

inline void resetColor() {
#ifdef _WIN32
    SetConsoleTextAttribute(GetStdHandle(STD_OUTPUT_HANDLE), 7);
#else
    cout << "\033[0m";
#endif
}

// ============================================================
//  Print Text with Color
// ============================================================
inline void printColored(const string& text, const string& color) {
    setColor(color);
    cout << text;
    resetColor();
}

inline void printColoredCenter(const string& text, const string& color) {
    setColor(color);
    int width = getConsoleWidth();
    int pad = (width - static_cast<int>(text.length())) / 2;
    if (pad > 0) cout << string(pad, ' ');
    cout << text << endl;
    resetColor();
}

// ============================================================
//  Color Code by Status (e.g., Appointment/Payment)
// ============================================================
inline void printStatus(const string& status) {
    string color;
    if (status == "Waiting" || status == "Pending") color = "red";
    else if (status == "Approved" || status == "Paid") color = "green";
    else if (status == "Completed") color = "blue";
    else if (status == "Cancelled") color = "yellow";
    else color = "";

    setColor(color);
    cout << left << setw(12) << status;
    resetColor();
}

// ============================================================
//  Create a Uniform Table Row
// ============================================================
inline string formatRow(initializer_list<pair<string, int>> columns) {
    ostringstream oss;
    for (auto& col : columns)
        oss << left << setw(col.second) << col.first;
    return oss.str();
}

// ============================================================
//  Inline FTXUI Message Popup
// ============================================================
#include <ftxui/component/component.hpp>
#include <ftxui/component/screen_interactive.hpp>
#include <ftxui/dom/elements.hpp>

inline void showMessage(const std::string& title, const std::string& message, ftxui::Color c) {
    using namespace ftxui;
    
    auto screen = ScreenInteractive::TerminalOutput();
    auto ok_btn = Button("OK", [&] { screen.ExitLoopClosure()(); });

    // Split the message by newline
    std::vector<Element> lines;
    std::stringstream ss(message);
    std::string line;
    while (std::getline(ss, line)) {
        lines.push_back(text(line) | center | color(c));
    }

    auto layout = Renderer(ok_btn, [&] {
        Elements content;
        content.push_back(text(title) | bold | center);
        content.push_back(separator());
        content.insert(content.end(), lines.begin(), lines.end());
        content.push_back(separator());
        content.push_back(ok_btn->Render() | center);

        return vbox(content) | borderRounded | center;
    });

    screen.Loop(layout);
}

inline bool confirmAction(const string& title, const string& message) {
    using namespace ftxui;
    bool confirmed = false;
    bool cancelled = false;
    auto screen = ScreenInteractive::TerminalOutput();

    auto yes_btn = Button("✅ Yes", [&] { confirmed = true; screen.ExitLoopClosure()(); });
    auto no_btn = Button("❌ No", [&] { cancelled = true; screen.ExitLoopClosure()(); });

    auto buttons = Container::Horizontal({ yes_btn, no_btn });
    auto layout = Renderer(buttons, [&] {
        return vbox({
            text(title) | bold | center | color(Color::Yellow),
            separator(),
            text(message) | center,
            separator(),
            hbox({ yes_btn->Render(), text("   "), no_btn->Render() }) | center,
            separator(),
            text("Use ↑↓ or click a button") | dim | center
            }) | borderRounded | center;
        });

    auto ui = CatchEvent(layout, [&](Event e) {
        if (e == Event::Escape) {
            cancelled = true;
            screen.ExitLoopClosure()();
            return true;
        }
        return false;
        });

    screen.Loop(ui);
    return confirmed && !cancelled;
}

#pragma once
#include "ftxui/dom/elements.hpp"

namespace ftxui {

    ftxui::Element vscroll_indicator(ftxui::Element child);
    ftxui::Element hscroll_indicator(ftxui::Element child);

}  // namespace ftxui

#endif
