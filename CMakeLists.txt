cmake_minimum_required(VERSION 3.16)

project(Sudoku VERSION 1.0.0 LANGUAGES CXX)

set(CMAKE_CXX_STANDARD 17)
set(CMAKE_CXX_STANDARD_REQUIRED ON)

set(EXECUTABLE_OUTPUT_PATH ${CMAKE_SOURCE_DIR}/bin)


add_subdirectory("src/game")



find_package(Qt6 REQUIRED COMPONENTS Widgets)

qt_standard_project_setup()

qt_add_executable(Sudoku
    src/window.cpp
    src/main.cpp
)

target_link_libraries(Sudoku PRIVATE Qt6::Widgets)

set_target_properties(Sudoku PROPERTIES
    WIN32_EXECUTABLE ON
    MACOSX_BUNDLE ON
)

target_link_libraries(${PROJECT_NAME} PRIVATE Game)
