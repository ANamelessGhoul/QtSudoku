project(Game VERSION 1.0)

add_library(${PROJECT_NAME} SHARED game.c)

if ("${CMAKE_BUILD_TYPE}" STREQUAL "Debug")
    target_compile_definitions("${PROJECT_NAME}" PUBLIC "_DEBUG")
endif()

file(GLOB_RECURSE PROJECT_SOURCES CONFIGURE_DEPENDS "${CMAKE_CURRENT_SOURCE_DIR}/*.c") # Define PROJECT_SOURCES as a list of all source files
target_sources(${PROJECT_NAME} PRIVATE ${PROJECT_SOURCES})
