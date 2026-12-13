add_executable(Calculator main.cpp)
target_link_libraries(Calculator
    PRIVATE
        libs::calculator
        libs::trace
)
