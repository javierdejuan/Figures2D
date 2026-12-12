cmake_minimum_required(VERSION 3.28)
project(Figures2D LANGUAGES CXX)

set(CMAKE_CXX_STANDARD 23)
set(CMAKE_CXX_STANDARD_REQUIRED ON)
set(CMAKE_CXX_EXTENSIONS OFF)

add_library(trace)
target_sources(trace
    PUBLIC
        FILE_SET CXX_MODULES FILES
            trace.cppm
)

add_library(shapes)
target_sources(shapes
    PUBLIC
        FILE_SET CXX_MODULES FILES
            shapes.cppm
)
target_link_libraries(shapes PUBLIC trace)

add_library(rest_api)
target_sources(rest_api
    PUBLIC
        FILE_SET CXX_MODULES FILES
            rest_api.cppm
    PRIVATE
        rest_api.cpp
)
target_link_libraries(rest_api PUBLIC shapes)
if(WIN32)
    target_link_libraries(rest_api PRIVATE ws2_32)
endif()

add_executable(Figures2D main.cpp)
target_link_libraries(Figures2D PRIVATE rest_api)

include(CTest)
if(BUILD_TESTING)
    add_executable(shapes_tests tests/shapes_test.cpp)
    target_link_libraries(shapes_tests PRIVATE rest_api)

    add_test(NAME shapes_tests COMMAND shapes_tests)

    add_custom_target(run_tests ALL
        COMMAND ${CMAKE_CTEST_COMMAND} --output-on-failure --test-dir ${CMAKE_BINARY_DIR}
        DEPENDS shapes_tests
        COMMENT "Running unit tests..."
        USES_TERMINAL
    )
endif()
