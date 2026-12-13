add_library(calculator)
add_library(libs::calculator ALIAS calculator)

target_sources(calculator
    PUBLIC
        FILE_SET CXX_MODULES FILES
            calculator.cppm
)
target_compile_features(calculator PUBLIC cxx_std_23)
target_link_libraries(calculator PRIVATE libs::trace)
