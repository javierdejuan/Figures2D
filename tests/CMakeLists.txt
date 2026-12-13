include(FetchContent)

set(INSTALL_GTEST OFF CACHE BOOL "" FORCE)
set(gtest_force_shared_crt ON CACHE BOOL "" FORCE)

FetchContent_Declare(
    googletest
    GIT_REPOSITORY https://github.com/google/googletest.git
    GIT_TAG        v1.16.0
    GIT_SHALLOW    TRUE
)
FetchContent_MakeAvailable(googletest)

add_executable(shapes_tests shapes_test.cpp)
target_link_libraries(shapes_tests
    PRIVATE
        GTest::gtest_main
        libs::rest_api
        libs::shapes
        libs::trace
)

include(GoogleTest)
gtest_discover_tests(shapes_tests)

add_executable(calculator_tests calculator_test.cpp)
target_link_libraries(calculator_tests
    PRIVATE
        GTest::gtest_main
        libs::calculator
        libs::trace
)
gtest_discover_tests(calculator_tests)

add_custom_target(run_tests ALL
    COMMAND ${CMAKE_CTEST_COMMAND} --output-on-failure --test-dir ${CMAKE_BINARY_DIR}
    DEPENDS shapes_tests calculator_tests
    COMMENT "Running unit tests..."
    USES_TERMINAL
)
