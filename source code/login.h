#pragma once
#include <string>
#include <cppconn/connection.h>

struct UserSession {
    int userID;
    std::string username;
    std::string role;
};

// Optional: keep the old CLI version if needed
UserSession loginUser(sql::Connection* con);
