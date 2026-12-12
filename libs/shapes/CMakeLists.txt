add_library(shapes)
add_library(libs::shapes ALIAS shapes)

target_sources(shapes
    PUBLIC
        FILE_SET CXX_MODULES FILES
            shapes.cppm
)
target_compile_features(shapes PUBLIC cxx_std_23)
target_link_libraries(shapes PRIVATE libs::trace)
