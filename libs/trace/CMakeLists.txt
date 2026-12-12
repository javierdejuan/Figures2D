add_library(trace)
add_library(libs::trace ALIAS trace)

target_sources(trace
    PUBLIC
        FILE_SET CXX_MODULES FILES
            trace.cppm
)
target_compile_features(trace PUBLIC cxx_std_23)
