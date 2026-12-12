add_executable(shapes_tests shapes_test.cpp)
target_link_libraries(shapes_tests
    PRIVATE
        libs::rest_api
        libs::shapes
        libs::trace
)

add_test(NAME shapes_tests COMMAND shapes_tests)

add_custom_target(run_tests ALL
    COMMAND ${CMAKE_CTEST_COMMAND} --output-on-failure --test-dir ${CMAKE_BINARY_DIR}
    DEPENDS shapes_tests
    COMMENT "Running unit tests..."
    USES_TERMINAL
)
