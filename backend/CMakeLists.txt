cmake_minimum_required(VERSION 3.20)

# Deliberately NOT add_subdirectory()'d from the repo root: this is its
# own project, built and deployed separately from the desktop app, whose
# build must not start pulling an HTTP framework and a SQLite
# amalgamation just to compile a GUI. Configure it on its own:
#
#   ./build.sh                  # from this directory, see its header
#
# or by hand, which is what the script does:
#
#   cmake -S backend -B backend/build -DCMAKE_BUILD_TYPE=Release
#   cmake --build backend/build -j
#
# See backend/README.md for running it.
project(familiar_telemetry VERSION 0.1.0 LANGUAGES C CXX)

# clangd, ccls and clang-tidy all read this; ./build.sh symlinks whichever
# build directory was configured last to ./compile_commands.json so the
# editor follows the build it was told to make, not a stale one.
set(CMAKE_EXPORT_COMPILE_COMMANDS ON)

set(CMAKE_CXX_STANDARD 20)
set(CMAKE_CXX_STANDARD_REQUIRED ON)
set(CMAKE_C_STANDARD 11)
set(CMAKE_C_STANDARD_REQUIRED ON)

if(NOT CMAKE_BUILD_TYPE AND NOT CMAKE_CONFIGURATION_TYPES)
    set(CMAKE_BUILD_TYPE Release CACHE STRING "" FORCE)
endif()

# Which HTTP backend to compile. The app code never includes a backend
# header - everything above http/server.h talks to our own Request/
# Response/Server types (see that header's own comment), so adding a
# backend means adding one .cpp that implements make_server() and one
# entry here, not touching handlers.
set(TELEMETRY_HTTP_BACKEND "crow" CACHE STRING "HTTP backend: crow")
set_property(CACHE TELEMETRY_HTTP_BACKEND PROPERTY STRINGS crow)

include(FetchContent)

# ─── SQLite ───────────────────────────────────────────────────────────────────
# The amalgamation rather than a system libsqlite3-dev: one .c file, no
# distro package to install on the deploy box, and the version is pinned
# by URL_HASH instead of being whatever the host happens to ship.
FetchContent_Declare(
    sqlite3
    URL https://sqlite.org/2026/sqlite-amalgamation-3540100.zip
    URL_HASH SHA256=0a9c8e34352dad46006aa82836d5383bff9dc6bc9ce5a60553c05aa30e6ad1f9
    DOWNLOAD_EXTRACT_TIMESTAMP TRUE
)
FetchContent_MakeAvailable(sqlite3)

add_library(sqlite3 STATIC ${sqlite3_SOURCE_DIR}/sqlite3.c)
target_include_directories(sqlite3 SYSTEM PUBLIC ${sqlite3_SOURCE_DIR})
target_compile_definitions(sqlite3
    PRIVATE
        # No loadable extensions: nothing here uses them, and leaving the
        # mechanism compiled in means a writable-DB attacker could load
        # arbitrary code. SQLITE_THREADSAFE=1 (the default) is required -
        # Crow serves on a thread pool and Db guards the handle with its
        # own mutex, but serialized mode is the safety net underneath.
        SQLITE_OMIT_LOAD_EXTENSION
        SQLITE_DQS=0
        SQLITE_DEFAULT_FOREIGN_KEYS=1
)
set_target_properties(sqlite3 PROPERTIES POSITION_INDEPENDENT_CODE ON)

# ─── nlohmann/json ────────────────────────────────────────────────────────────
# Chosen over the JSON that Crow already bundles, on purpose: crow::json
# would put a backend type in every handler signature and defeat the
# swap this layout exists for. Single header, so the cost is a download.
FetchContent_Declare(
    nlohmann_json
    URL https://github.com/nlohmann/json/releases/download/v3.12.0/include.zip
    URL_HASH SHA256=b8cb0ef2dd7f57f18933997c9934bb1fa962594f701cd5a8d3c2c80541559372
    DOWNLOAD_EXTRACT_TIMESTAMP TRUE
)
FetchContent_MakeAvailable(nlohmann_json)

add_library(nlohmann_json_header INTERFACE)
target_include_directories(nlohmann_json_header SYSTEM INTERFACE
    ${nlohmann_json_SOURCE_DIR}/single_include)

# ─── OpenSSL ──────────────────────────────────────────────────────────────────
# SHA-256 for the install-id hash and RAND_bytes for the per-deployment
# salt. Not TLS: the server listens on loopback and a reverse proxy
# terminates HTTPS, so Crow's own SSL support stays off.
find_package(OpenSSL REQUIRED COMPONENTS Crypto)

# ─── HTTP backend ─────────────────────────────────────────────────────────────
if(TELEMETRY_HTTP_BACKEND STREQUAL "crow")
    # Standalone asio, header-only. Crow with CROW_USE_BOOST=OFF (its
    # default) does find_package(asio REQUIRED) through its own bundled
    # cmake/Findasio.cmake, which boils down to find_path(ASIO_INCLUDE_DIR
    # asio.hpp) - so the fetched copy is wired in by setting that cache
    # variable before Crow configures, with no system package needed.
    #
    # The archive carries the headers twice: <root>/include/asio.hpp and
    # <root>/asio/include as a symlink to it. Point at the real one.
    FetchContent_Declare(
        asio
        GIT_REPOSITORY https://github.com/chriskohlhoff/asio.git
        GIT_TAG asio-1-38-2
        GIT_SHALLOW TRUE
        GIT_PROGRESS TRUE
    )
    FetchContent_MakeAvailable(asio)
    set(ASIO_INCLUDE_DIR "${asio_SOURCE_DIR}/asio/include" CACHE PATH "" FORCE)

    set(CROW_BUILD_EXAMPLES OFF CACHE BOOL "" FORCE)
    set(CROW_BUILD_TESTS OFF CACHE BOOL "" FORCE)
    set(CROW_INSTALL OFF CACHE BOOL "" FORCE)
    set(CROW_USE_BOOST OFF CACHE BOOL "" FORCE)
    FetchContent_Declare(
        crow
        GIT_REPOSITORY https://github.com/CrowCpp/Crow.git
        GIT_TAG v1.3.4
        GIT_SHALLOW TRUE
        GIT_PROGRESS TRUE
    )
    FetchContent_MakeAvailable(crow)

    set(TELEMETRY_BACKEND_SOURCES src/http/server_crow.cpp)
    set(TELEMETRY_BACKEND_LIBS Crow::Crow)
else()
    message(FATAL_ERROR
        "Unknown TELEMETRY_HTTP_BACKEND '${TELEMETRY_HTTP_BACKEND}'")
endif()

# ─── The server ───────────────────────────────────────────────────────────────
# Everything except main() and the backend adapter, so the test target at
# the bottom of this file links the same objects the binary runs - and so
# that it can link them WITHOUT a backend, supplying its own
# make_server()/backend_name() instead (tests/fake_backend.cpp). That the
# tests build at all with no Crow anywhere is the check that the seam in
# src/http/server.h has not quietly leaked.
add_library(telemetry_core STATIC
    src/cache.cpp
    src/config.cpp
    src/db.cpp
    src/handlers.cpp
    src/hashing.cpp
    src/netbudget.cpp
    src/netmask.cpp
    src/ratelimit.cpp
    src/http/server.cpp
)
target_include_directories(telemetry_core PUBLIC src)
target_link_libraries(telemetry_core
    PUBLIC
        nlohmann_json_header
        sqlite3
    PRIVATE
        OpenSSL::Crypto
)

add_executable(familiar-telemetry
    src/main.cpp
    ${TELEMETRY_BACKEND_SOURCES}
)
target_link_libraries(familiar-telemetry
    PRIVATE
        telemetry_core
        ${TELEMETRY_BACKEND_LIBS}
        OpenSSL::Crypto
)

if(CMAKE_CXX_COMPILER_ID MATCHES "GNU|Clang")
    target_compile_options(telemetry_core PRIVATE -Wall -Wextra -Wpedantic)
    target_compile_options(familiar-telemetry PRIVATE -Wall -Wextra)
endif()


# ─── Tests ────────────────────────────────────────────────────────────────────
# Same GoogleTest version the client uses (../CMakeLists.txt), fetched
# the same way, so there is one framework to know across both trees.
# Unlike the client, where the suite is linked into the app binary and
# run with "familiar -t", this is a separate executable: there is no GUI
# to stay out of the way of, and a server that can run its own tests is
# a server that ships its test framework.
option(TELEMETRY_BUILD_TESTS "Build the telemetry server test suite" ON)

if(TELEMETRY_BUILD_TESTS)
    FetchContent_Declare(
        googletest
        GIT_REPOSITORY https://github.com/google/googletest.git
        GIT_TAG v1.18.0
        GIT_SHALLOW TRUE
        GIT_PROGRESS TRUE
    )
    set(gtest_force_shared_crt ON CACHE BOOL "" FORCE)
    set(INSTALL_GTEST OFF CACHE BOOL "" FORCE)
    FetchContent_MakeAvailable(googletest)

    enable_testing()

    add_executable(telemetry-tests
        tests/fake_backend.cpp
        tests/cache_test.cpp
        tests/config_test.cpp
        tests/db_test.cpp
        tests/handlers_test.cpp
        tests/hashing_test.cpp
        tests/netbudget_test.cpp
        tests/netmask_test.cpp
        tests/ratelimit_test.cpp
    )
    target_include_directories(telemetry-tests PRIVATE tests)
    target_link_libraries(telemetry-tests
        PRIVATE
            telemetry_core
            GTest::gtest_main
            OpenSSL::Crypto
    )
    if(CMAKE_CXX_COMPILER_ID MATCHES "GNU|Clang")
        target_compile_options(telemetry-tests PRIVATE -Wall -Wextra)
    endif()

    add_test(NAME telemetry-tests COMMAND telemetry-tests)
endif()
