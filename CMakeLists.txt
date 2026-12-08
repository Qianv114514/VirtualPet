cmake_minimum_required(VERSION 3.21)
project(PetGarden VERSION 1.0 LANGUAGES CXX)

set(CMAKE_CXX_STANDARD 17)
set(CMAKE_CXX_STANDARD_REQUIRED ON)
set(CMAKE_CXX_EXTENSIONS OFF)
set(CMAKE_AUTOMOC ON)
set(CMAKE_AUTORCC ON)

if(MSVC)
    add_compile_options(/utf-8 /W4)
else()
    add_compile_options(-Wall -Wextra -Wpedantic)
endif()

find_package(Qt6 6.5 REQUIRED COMPONENTS Core Widgets)

add_library(garden_model STATIC src/CareModel.cpp src/SaveStore.cpp)
target_include_directories(garden_model PUBLIC src)
target_link_libraries(garden_model PUBLIC Qt6::Core)

add_library(garden_window STATIC src/MainWindow.cpp src/PetScene.cpp src/PetAnimation.cpp assets/rooms.qrc)
target_link_libraries(garden_window PUBLIC garden_model Qt6::Widgets)
add_executable(PetGarden WIN32 src/main.cpp)
target_link_libraries(PetGarden PRIVATE garden_window)

include(CTest)
if(BUILD_TESTING)
    find_package(Qt6 6.5 REQUIRED COMPONENTS Test)
    add_executable(model_checks tests/model_checks.cpp)
    target_link_libraries(model_checks PRIVATE garden_model)
    add_test(NAME model_checks COMMAND model_checks)
    add_executable(window_checks tests/window_checks.cpp)
    target_link_libraries(window_checks PRIVATE garden_window Qt6::Test)
    add_test(NAME window_checks COMMAND window_checks
        -o -,txt -o "${CMAKE_CURRENT_BINARY_DIR}/window_checks.log,txt")
endif()
