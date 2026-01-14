// input_validation.h
#ifndef INPUT_VALIDATION_H
#define INPUT_VALIDATION_H

#include <iostream>
#include "format_utils.h"
#include <string>
#include <regex>
#include <algorithm>

using namespace std;

inline bool validatePatientInput(
    const string& name,
    const string& ic,
    const string& age_str,
    const string& gender,
    const string& phone,
    const string& type,
    string& error_msg
) {
    regex phoneRegex("^[0-9]{10,11}$");

    if (name.length() < 3)
        error_msg = "Name must be at least 3 characters.";
    else if (ic.empty())
        error_msg = "This field cannot be empty.";
    else if (ic.length() < 9 && ic.length() > 12)
        error_msg = "This field must between 9 - 12 characters..";
    else if (age_str.empty() || !all_of(age_str.begin(), age_str.end(), ::isdigit))
        error_msg = "Age must be a number.";
    else {
        int age = stoi(age_str);
        if (age < 1 || age > 120)
            error_msg = "Age must be between 1 and 120.";
    }

    if (!error_msg.empty()) return false;

    if (gender != "Male" && gender != "Female")
        error_msg = "Gender must be Male or Female.";
    else if (!regex_match(phone, phoneRegex))
        error_msg = "Phone number must be 10–11 digits.";
    else if (type != "Local" && type != "Non-Local")
        error_msg = "Patient type must be Local or Non-Local.";

    return error_msg.empty();
}

inline bool validateStaffInput(
    const string& name,
    const string& ic,
    const string& phone,
    const string& email,
    string& error_msg
) {
    regex phoneRegex("^[0-9]{10,11}$");
    regex emailRegex(R"(^[\w\.-]+@[\w\.-]+\.\w+$)");

    if (name.length() < 3)
        error_msg = "Name must be at least 3 characters.";
    else if (ic.empty() || !all_of(ic.begin(), ic.end(), ::isdigit))
        error_msg = "IC number must be a number.";
    else if (ic.length() != 12)
        error_msg = "IC number must be 12 characters..";
    else if (!regex_match(phone, phoneRegex))
        error_msg = "Phone number must be 10–11 digits.";
    else if (!regex_match(email, emailRegex))
        error_msg = "Invalid email format.";

    return error_msg.empty();
}

inline bool validateDoctorInput(
    const string& name,
    const string& ic,
    const string& specialty,
    const string& phone,
    const string& email,
    string& error_msg
) {
    regex phoneRegex("^[0-9]{10,11}$");
    regex emailRegex(R"(^[\w\.-]+@[\w\.-]+\.\w+$)");

    if (name.length() < 3)
        error_msg = "Name must be at least 3 characters.";
    else if (ic.empty() || !all_of(ic.begin(), ic.end(), ::isdigit))
        error_msg = "IC number must be a number.";
    else if (ic.length() != 12)
        error_msg = "IC number must be 12 characters..";
    else if (specialty.empty())
        error_msg = "Specialty cannot be empty.";
    else if (!regex_match(phone, phoneRegex))
        error_msg = "Phone number must be 10–11 digits.";
    else if (!regex_match(email, emailRegex))
        error_msg = "Invalid email format.";

    return error_msg.empty();
}

inline int getValidatedInt(const string& prompt, int minVal = 1) {
    int num;
    while (true) {
        printCenteredInputLine(prompt);
        if (cin >> num && num >= minVal) {
            cin.ignore();
            return num;
        }
        else {
            printCenteredLine("Invalid input. Enter a valid number.");
            cin.clear();
            cin.ignore(10000, '\n');
        }
    }
}

inline string hashPassword(const string& password) {
    hash<string> hasher;
    size_t hashed = hasher(password);
    stringstream ss;
    ss << hex << hashed;
    return ss.str();
}
#endif

