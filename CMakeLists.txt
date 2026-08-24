cmake_minimum_required(VERSION 3.20)

project(browser_engine VERSION 0.1.0 LANGUAGES CXX)

find_package(Threads REQUIRED)

find_program(BROWSER_ENGINE_NODE_EXECUTABLE node)

if(APPLE)
    enable_language(OBJCXX)
endif()

set(CMAKE_EXPORT_COMPILE_COMMANDS ON)

set(CMAKE_CXX_STANDARD 20)
set(CMAKE_CXX_STANDARD_REQUIRED ON)
set(CMAKE_CXX_EXTENSIONS OFF)

option(BROWSER_ENGINE_BUILD_TESTS "Build foundation tests" ON)

set(BROWSER_ENGINE_SOURCES
    src/config.cpp
    src/css.cpp
    src/fixture_loader.cpp
    src/html.cpp
    src/interaction.cpp
    src/layout.cpp
    src/logger.cpp
    src/navigation.cpp
    src/privacy.cpp
    src/script.cpp
    src/url.cpp
)

if(APPLE)
    list(APPEND BROWSER_ENGINE_SOURCES src/window_macos.mm)
else()
    list(APPEND BROWSER_ENGINE_SOURCES src/window_headless.cpp)
endif()

file(GLOB_RECURSE BROWSER_ENGINE_FORMAT_FILES CONFIGURE_DEPENDS
    ${CMAKE_SOURCE_DIR}/include/*.hpp
    ${CMAKE_SOURCE_DIR}/src/*.cpp
    ${CMAKE_SOURCE_DIR}/tests/*.cpp
)

add_library(browser_core
    ${BROWSER_ENGINE_SOURCES}
)

target_include_directories(browser_core PUBLIC include)
target_link_libraries(browser_core PUBLIC Threads::Threads)

if(BROWSER_ENGINE_NODE_EXECUTABLE)
    target_compile_definitions(browser_core PRIVATE BROWSER_ENGINE_NODE_EXECUTABLE="${BROWSER_ENGINE_NODE_EXECUTABLE}")
    message(STATUS "Node.js found; standards JavaScript subprocess runtime enabled")
else()
    message(STATUS "Node.js not found; restricted JavaScript fallback enabled")
endif()

find_package(ZLIB QUIET)
if(ZLIB_FOUND)
    target_link_libraries(browser_core PUBLIC ZLIB::ZLIB)
    target_compile_definitions(browser_core PUBLIC BROWSER_ENGINE_HAS_ZLIB=1)
else()
    message(STATUS "Zlib not found; gzip and deflate decoding is disabled")
endif()

find_package(OpenSSL QUIET)
if(OpenSSL_FOUND)
    target_link_libraries(browser_core PUBLIC OpenSSL::SSL OpenSSL::Crypto)
    target_compile_definitions(browser_core PUBLIC BROWSER_ENGINE_HAS_OPENSSL=1)
else()
    message(STATUS "OpenSSL not found; HTTPS is disabled")
endif()

if(CMAKE_CXX_COMPILER_ID MATCHES "Clang|GNU")
    target_compile_options(browser_core PRIVATE -Wall -Wextra -Wpedantic -Wconversion -Wshadow)
elseif(MSVC)
    target_compile_options(browser_core PRIVATE /W4 /permissive-)
endif()

find_program(CLANG_FORMAT_EXECUTABLE clang-format)
if(CLANG_FORMAT_EXECUTABLE)
    add_custom_target(format
        COMMAND ${CLANG_FORMAT_EXECUTABLE} -i ${BROWSER_ENGINE_FORMAT_FILES}
        WORKING_DIRECTORY ${CMAKE_SOURCE_DIR}
        COMMENT "Formatting C++ sources"
    )
    add_custom_target(format-check
        COMMAND ${CLANG_FORMAT_EXECUTABLE} --dry-run --Werror ${BROWSER_ENGINE_FORMAT_FILES}
        WORKING_DIRECTORY ${CMAKE_SOURCE_DIR}
        COMMENT "Checking C++ formatting"
    )
else()
    add_custom_target(format
        COMMAND ${CMAKE_COMMAND} -E echo "clang-format not found - install it to format sources"
    )
    add_custom_target(format-check
        COMMAND ${CMAKE_COMMAND} -E echo "clang-format not found - formatting check skipped"
    )
endif()

find_program(CLANG_TIDY_EXECUTABLE clang-tidy)
if(CLANG_TIDY_EXECUTABLE)
    add_custom_target(lint
        COMMAND ${CLANG_TIDY_EXECUTABLE} -p=${CMAKE_BINARY_DIR} ${BROWSER_ENGINE_SOURCES}
        WORKING_DIRECTORY ${CMAKE_SOURCE_DIR}
        COMMENT "Running clang-tidy"
    )
else()
    add_custom_target(lint
        COMMAND ${CMAKE_COMMAND} -E echo "clang-tidy not found - static analysis skipped"
    )
endif()

add_executable(browser-engine src/main.cpp)
target_link_libraries(browser-engine PRIVATE browser_core)
if(APPLE)
    target_link_libraries(browser-engine PRIVATE "-framework Cocoa")
    set_source_files_properties(src/window_macos.mm PROPERTIES COMPILE_OPTIONS "-fobjc-arc")
endif()

include(CTest)
if(BROWSER_ENGINE_BUILD_TESTS)
    add_executable(browser-foundation-tests tests/foundation_tests.cpp)
    target_link_libraries(browser-foundation-tests PRIVATE browser_core)
    add_test(NAME browser-foundation-tests COMMAND browser-foundation-tests)

    add_executable(browser-navigation-tests tests/navigation_tests.cpp)
    target_link_libraries(browser-navigation-tests PRIVATE browser_core)
    add_test(NAME browser-navigation-tests COMMAND browser-navigation-tests)

    add_executable(browser-html-tests tests/html_tests.cpp)
    target_link_libraries(browser-html-tests PRIVATE browser_core)
    add_test(NAME browser-html-tests COMMAND browser-html-tests)

    add_executable(browser-css-tests tests/css_tests.cpp)
    target_link_libraries(browser-css-tests PRIVATE browser_core)
    add_test(NAME browser-css-tests COMMAND browser-css-tests)

    add_executable(browser-layout-tests tests/layout_tests.cpp)
    target_link_libraries(browser-layout-tests PRIVATE browser_core)
    add_test(NAME browser-layout-tests COMMAND browser-layout-tests)

    add_executable(browser-interaction-tests tests/interaction_tests.cpp)
    target_link_libraries(browser-interaction-tests PRIVATE browser_core)
    add_test(NAME browser-interaction-tests COMMAND browser-interaction-tests)

    add_executable(browser-script-tests tests/script_tests.cpp)
    target_link_libraries(browser-script-tests PRIVATE browser_core)
    add_test(NAME browser-script-tests COMMAND browser-script-tests)

    add_executable(browser-privacy-tests tests/privacy_tests.cpp)
    target_link_libraries(browser-privacy-tests PRIVATE browser_core)
    add_test(NAME browser-privacy-tests COMMAND browser-privacy-tests)
endif()

find_program(SWIPL_EXECUTABLE swipl)
if(SWIPL_EXECUTABLE)
    add_test(
        NAME prolog-policy-validation
        COMMAND ${SWIPL_EXECUTABLE} -q -s ${CMAKE_SOURCE_DIR}/prolog/browser_policy.pl
                -g validate_default_config -t halt
    )
else()
    message(STATUS "SWI-Prolog not found; Prolog validation test is disabled")
endif()
