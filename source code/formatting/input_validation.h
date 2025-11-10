// input_validation.h
#ifndef INPUT_VALIDATION_H
#define INPUT_VALIDATION_H

#include <iostream>
#include "format_utils.h"
#include <string>
#include <regex>

using namespace std;

inline string getValidatedString(const string& prompt, int minLen = 1) {
    string input;
    do {
        printCenteredInputLine(prompt);
        getline(cin, input);
        if (input.length() < minLen)
            cout << endl;
            printCenteredLine("Input too short. Please try again.");
    } while (input.length() < minLen);
    return input;
}

inline bool validateIC(const string& ic) {
    // Malaysian IC: 12 digits
    regex icPattern("^[0-9]{12}$");

    // Passport: 8–12 alphanumeric characters (letters + numbers)
    regex passportPattern("^[A-Za-z0-9]{8,12}$");

    if (regex_match(ic, icPattern)) {
        return true; // valid Malaysian IC
    }
    else if (regex_match(ic, passportPattern)) {
        return true; // valid Passport
    }
    else {
        printCenteredLine("Invalid IC / Passport format.Must be 12 digits(IC) or 8–12 alphanumeric(Passport).");
        return false;
    }
}

inline string getValidatedIC() {
    string ic;
    bool valid = false;

    do {
        printCenteredInputLine("Enter IC Number / Passport Number: ");
        cin >> ic;
        valid = validateIC(ic);
        if (!valid) {
            printCenteredLine("Please re-enter a valid IC/Passport number.");
        }
    } while (!valid);

    return ic;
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

inline string getValidatedGender() {
    string gender;
    do {
        printCenteredInputLine("Enter Gender (Male/Female): ");
        getline(cin, gender);
        if (gender == "Male" || gender == "Female" || gender == "male" || gender == "female")
            break;
        printCenteredLine("Invalid gender. Please enter M or F.");
    } while (true);
    return gender;
}

inline string getValidatedPhone() {
    string phone;
    regex phoneRegex("^[0-9]{10,15}$");
    do {
        printCenteredInputLine("Enter Phone: ");
        getline(cin, phone);
        if (regex_match(phone, phoneRegex))
            break;
        printCenteredLine("Invalid phone number format.");
    } while (true);
    return phone;
}

inline string getValidatedPatientType() {
    string type;
    do {
        printCenteredInputLine("Enter Patient Type (Local/Non-Local): ");
        getline(cin, type);
        if (type == "Local" || type == "Non-Local" || type == "local" || type == "non-local")
            break;
        printCenteredLine("Invalid Patient Type. Please enter Local or Non-Local.");
    } while (true);
    return type;
}

inline string hashPassword(const string& password) {
    hash<string> hasher;
    size_t hashed = hasher(password);
    stringstream ss;
    ss << hex << hashed;
    return ss.str();
}
#endif

