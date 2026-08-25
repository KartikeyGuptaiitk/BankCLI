cmake_minimum_required(VERSION 3.15)
project(BankingSystemCLI VERSION 0.1.0 LANGUAGES CXX)

set(CMAKE_CXX_STANDARD 17)
set(CMAKE_CXX_STANDARD_REQUIRED ON)
set(CMAKE_CXX_EXTENSIONS OFF)

option(BUILD_WITH_SQLITE "Enable SQLite persistence (else text files)" OFF)
option(BUILD_WITH_MYSQL "Enable MySQL persistence (else text files)" OFF)

add_compile_definitions($<$<BOOL:${BUILD_WITH_SQLITE}>:USE_SQLITE>)
add_compile_definitions($<$<BOOL:${BUILD_WITH_MYSQL}>:USE_MYSQL>)

file(GLOB_RECURSE PROJECT_HEADERS CONFIGURE_DEPENDS "include/*.h")
file(GLOB_RECURSE PROJECT_SOURCES CONFIGURE_DEPENDS "src/*.cpp")

add_executable(banking_cli ${PROJECT_HEADERS} ${PROJECT_SOURCES})

target_include_directories(banking_cli PRIVATE include)

if (BUILD_WITH_SQLITE)
    find_package(SQLite3 REQUIRED)
    target_link_libraries(banking_cli PRIVATE SQLite::SQLite3)
endif()

if (BUILD_WITH_MYSQL)
    # Try to find MySQL Connector/C++ 8/9
    # Users may need to set CMAKE_PREFIX_PATH to the MySQL Connector installation
    if (NOT MYSQLCPPCONN_INCLUDE_DIR)
        find_path(MYSQLCPPCONN_INCLUDE_DIR NAMES mysql/jdbc.h jdbc/cppconn/driver.h)
    endif()
    if (NOT MYSQLCPPCONN_LIB)
        find_library(MYSQLCPPCONN_LIB NAMES mysqlcppconn9 mysqlcppconn8 mysqlcppconn)
    endif()
    if (NOT MYSQLCPPCONN_INCLUDE_DIR OR NOT MYSQLCPPCONN_LIB)
        message(FATAL_ERROR "MySQL Connector/C++ not found. Please install and set CMAKE_PREFIX_PATH or MYSQLCPPCONN_INCLUDE_DIR/MYSQLCPPCONN_LIB.")
    endif()
    target_include_directories(banking_cli PRIVATE ${MYSQLCPPCONN_INCLUDE_DIR})
    target_link_libraries(banking_cli PRIVATE ${MYSQLCPPCONN_LIB})
endif()

# Windows specific flags (suppress unsafe CRT warnings)
if (MSVC)
    target_compile_definitions(banking_cli PRIVATE _CRT_SECURE_NO_WARNINGS)
endif()

install(TARGETS banking_cli RUNTIME DESTINATION bin)
