cmake_minimum_required(VERSION 3.10)
project(PasswordGenerator VERSION 1.0 LANGUAGES CXX)

set(CMAKE_CXX_STANDARD 17)
set(CMAKE_CXX_STANDARD_REQUIRED ON)

set(CMAKE_CXX_FLAGS "${CMAKE_CXX_FLAGS} -Wall -Wextra -Wpedantic")
set(CMAKE_CXX_FLAGS "${CMAKE_CXX_FLAGS} -Wconversion -Wsign-conversion -Wcast-qual")
set(CMAKE_CXX_FLAGS "${CMAKE_CXX_FLAGS} -Wold-style-cast -Wshadow")
set(CMAKE_CXX_FLAGS "${CMAKE_CXX_FLAGS} -Wformat=2 -Wformat-security")
set(CMAKE_CXX_FLAGS "${CMAKE_CXX_FLAGS} -Wno-missing-field-initializers")

# Build type defaults
if(NOT CMAKE_BUILD_TYPE AND NOT CMAKE_CONFIGURATION_TYPES)
    set(CMAKE_BUILD_TYPE Release CACHE STRING "Choose the type of build." FORCE)
endif()

set(CMAKE_CXX_FLAGS_RELEASE "-O3 -DNDEBUG")
set(CMAKE_CXX_FLAGS_DEBUG "-O0 -g3")

set(SOURCE_FILES
    src/random.cpp
    src/parser/parse_arguments.cpp
    src/credential/credential.cpp
    src/preset/preset.cpp
    src/main.cpp
    src/password/password_generator.cpp
    src/password/password_entropy.cpp
    src/password/password_blacklist.cpp
    src/password/password_honey.cpp
    src/password/password_mutator.cpp
    src/ui/color.cpp
    src/ui/ansi_printer.cpp
    src/ui/ui_helpers.cpp
    src/file_manager/file_manager_fs.cpp
    src/file_manager/file_manager_io.cpp
)

add_executable(PasswordGenerator ${SOURCE_FILES})
target_compile_definitions(PasswordGenerator PRIVATE
    PASSWORD_GENERATOR_VERSION="${PROJECT_VERSION}"
)

if(POLICY CMP0167)
    cmake_policy(SET CMP0167 OLD)
endif()

find_package(Boost 1.71 REQUIRED COMPONENTS program_options)

target_include_directories(PasswordGenerator PRIVATE
    ${CMAKE_CURRENT_SOURCE_DIR}/src
    ${Boost_INCLUDE_DIRS}
)

target_link_libraries(PasswordGenerator PRIVATE Boost::program_options)

if(WIN32)
    target_link_libraries(PasswordGenerator PRIVATE bcrypt advapi32)
endif()

include(CTest)
if(BUILD_TESTING)
    add_executable(file_output_test tests/file_output_test.cpp
        src/file_manager/file_manager_fs.cpp src/file_manager/file_manager_io.cpp)
    target_include_directories(file_output_test PRIVATE ${CMAKE_CURRENT_SOURCE_DIR}/src)
    if(WIN32)
        target_link_libraries(file_output_test PRIVATE advapi32)
    endif()
    add_test(NAME file_output COMMAND file_output_test)
    if(CMAKE_VERSION VERSION_LESS 3.12)
        find_package(PythonInterp 3 QUIET)
        set(TEST_PYTHON ${PYTHON_EXECUTABLE})
    else()
        find_package(Python3 COMPONENTS Interpreter QUIET)
        set(TEST_PYTHON ${Python3_EXECUTABLE})
    endif()
    if(TEST_PYTHON)
        add_test(NAME cli_regression COMMAND ${TEST_PYTHON}
            ${CMAKE_CURRENT_SOURCE_DIR}/tests/cli_regression.py $<TARGET_FILE:PasswordGenerator>)
    endif()
endif()
