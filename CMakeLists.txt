cmake_minimum_required(VERSION 3.20)
project(Workshop VERSION 1.1.0 LANGUAGES CXX)

set(CMAKE_CXX_STANDARD 17)
set(CMAKE_CXX_STANDARD_REQUIRED ON)
set(CMAKE_CXX_EXTENSIONS OFF)

if(MSVC)
    add_compile_options(/W4 /permissive- /utf-8)
else()
    add_compile_options(-Wall -Wextra -Wpedantic)
endif()

add_library(workshop_core
    src/Inventory.cpp
    src/Workshop.cpp
    src/SaveGame.cpp
)
target_include_directories(workshop_core PUBLIC src)

add_executable(workshop src/WorkshopLearning.cpp src/Localization.cpp)
target_link_libraries(workshop PRIVATE workshop_core)

include(CTest)
if(BUILD_TESTING)
    add_executable(workshop_tests tests/WorkshopTests.cpp)
    target_link_libraries(workshop_tests PRIVATE workshop_core)
    add_test(NAME workshop_tests COMMAND workshop_tests)
    add_test(NAME workshop_console_smoke
        COMMAND ${CMAKE_COMMAND}
            "-DGAME=$<TARGET_FILE:workshop>"
            "-DTEST_DIR=${CMAKE_CURRENT_BINARY_DIR}/console-smoke"
            -P "${CMAKE_CURRENT_SOURCE_DIR}/tests/ConsoleSmoke.cmake"
    )
endif()
