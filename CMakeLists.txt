cmake_minimum_required(VERSION 3.20)
cmake_policy(VERSION 3.20)
if(POLICY CMP0141)
  cmake_policy(SET CMP0141 OLD)
endif()
set(CMAKE_POLICY_VERSION_MINIMUM 3.5)
project(cppinternetarchive VERSION 5.9.0 LANGUAGES CXX)

set(CMAKE_CXX_STANDARD 17)
set(CMAKE_CXX_STANDARD_REQUIRED ON)
set(CMAKE_POSITION_INDEPENDENT_CODE ON)

include(FetchContent)

# cpp-httplib - HTTP client (replaces Python requests)
FetchContent_Declare(
    cpp-httplib
    GIT_REPOSITORY https://github.com/yhirose/cpp-httplib.git
    GIT_TAG v0.18.1
)
set(HTTPLIB_USE_NONEXISTENT_OPENSSL ON CACHE BOOL "" FORCE)
FetchContent_MakeAvailable(cpp-httplib)

# nlohmann/json (replaces ujson + jsonpatch)
FetchContent_Declare(
    nlohmann-json
    GIT_REPOSITORY https://github.com/nlohmann/json.git
    GIT_TAG v3.11.3
)
FetchContent_MakeAvailable(nlohmann-json)

# Library sources
set(IA_LIB_SOURCES
    src/session.cpp
    src/item.cpp
    src/files.cpp
    src/search.cpp
    src/iarequest.cpp
    src/catalog.cpp
    src/config.cpp
    src/utils.cpp
    src/auth.cpp
    src/api.cpp
)

# Library target
add_library(cppinternetarchive ${IA_LIB_SOURCES})
target_include_directories(cppinternetarchive
    PUBLIC
        $<BUILD_INTERFACE:${CMAKE_CURRENT_SOURCE_DIR}/include>
        $<INSTALL_INTERFACE:include>
    PRIVATE
        ${CMAKE_CURRENT_BINARY_DIR}
)
target_link_libraries(cppinternetarchive
    PUBLIC
        nlohmann_json::nlohmann_json
        httplib::httplib
)

# CLI target
add_executable(ia
    cli/ia.cpp
    cli/cli_utils.cpp
    cli/ia_download.cpp
    cli/ia_upload.cpp
    cli/ia_metadata.cpp
    cli/ia_delete.cpp
    cli/ia_search.cpp
    cli/ia_list.cpp
    cli/ia_tasks.cpp
    cli/ia_reviews.cpp
    cli/ia_copy.cpp
    cli/ia_move.cpp
    cli/ia_flag.cpp
    cli/ia_configure.cpp
    cli/ia_account.cpp
    cli/ia_simplelists.cpp
)
target_link_libraries(ia PRIVATE cppinternetarchive)

# Tests
enable_testing()
find_package(doctest QUIET)
if(NOT doctest_FOUND)
    FetchContent_Declare(
        doctest
        GIT_REPOSITORY https://github.com/doctest/doctest.git
        GIT_TAG v2.4.11
    )
    FetchContent_MakeAvailable(doctest)
endif()

function(add_ia_test name)
    add_executable(${name} tests/${name}.cpp)
    target_link_libraries(${name} PRIVATE cppinternetarchive doctest::doctest)
    add_test(NAME ${name} COMMAND ${name})
endfunction()

add_ia_test(test_exceptions)
add_ia_test(test_utils)
add_ia_test(test_config)
add_ia_test(test_session)
add_ia_test(test_item)
add_ia_test(test_files)
add_ia_test(test_search)
add_ia_test(test_iarequest)
add_ia_test(test_api)
