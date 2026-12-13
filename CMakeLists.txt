cmake_minimum_required(VERSION 3.28)
project(Figures2D LANGUAGES CXX)

set(CMAKE_CXX_STANDARD 23)
set(CMAKE_CXX_STANDARD_REQUIRED ON)
set(CMAKE_CXX_EXTENSIONS OFF)

option(BUILD_FIGURES2D_APP "Build the Figures2D REST API application" ${PROJECT_IS_TOP_LEVEL})
option(BUILD_CALCULATOR_APP "Build the Calculator Visitor-pattern application" ${PROJECT_IS_TOP_LEVEL})

add_subdirectory(libs)

if(BUILD_FIGURES2D_APP)
    add_subdirectory(Figures2D)
endif()

if(BUILD_CALCULATOR_APP)
    add_subdirectory(Calculator)
endif()

include(CTest)
if(BUILD_TESTING AND PROJECT_IS_TOP_LEVEL)
    add_subdirectory(tests)
endif()
