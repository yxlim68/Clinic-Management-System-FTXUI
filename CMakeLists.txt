cmake_minimum_required(VERSION 3.15)  # Use 3.15 or higher for FetchContent
project(ClinicManagementSystem)

set(CMAKE_CXX_STANDARD 20)
set(CMAKE_CXX_STANDARD_REQUIRED ON)

# ---------------- MySQL Connector ----------------
set(MYSQL_CONNECTOR_DIR "C:/Users/User/Desktop/Workshop1/Clinic Management System/mysql-connector")

# Include directories (legacy JDBC API)
include_directories("${MYSQL_CONNECTOR_DIR}/include/jdbc")
link_directories("${MYSQL_CONNECTOR_DIR}/lib64/vs14")
include_directories("${CMAKE_BINARY_DIR}/_deps/ftxui-src/src")

# ---------------- FTXUI ----------------
include(FetchContent)
FetchContent_Declare(
  ftxui
  GIT_REPOSITORY https://github.com/ArthurSonzogni/FTXUI.git
  GIT_TAG v6.1.9  # Use latest stable
)
FetchContent_MakeAvailable(ftxui)

# ---------------- Source Files ----------------
file(GLOB_RECURSE SRC_FILES
    "${CMAKE_SOURCE_DIR}/source code/*.cpp"
)

add_definitions(-DNOMINMAX -DWIN32_LEAN_AND_MEAN -DNO_STD_BYTE)

# ---------------- Executable ----------------
add_executable(ClinicManagementSystem ${SRC_FILES})

# ---------------- Link Libraries ----------------
target_link_libraries(ClinicManagementSystem
    PRIVATE
    mysqlcppconn        # Legacy MySQL C++ connector
    ftxui::screen
    ftxui::dom
    ftxui::component
)
