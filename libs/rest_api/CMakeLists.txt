add_library(rest_api)
add_library(libs::rest_api ALIAS rest_api)

target_sources(rest_api
    PUBLIC
        FILE_SET CXX_MODULES FILES
            rest_api.cppm
    PRIVATE
        rest_api.cpp
)
target_compile_features(rest_api PUBLIC cxx_std_23)
target_link_libraries(rest_api
    PUBLIC
        libs::shapes
    PRIVATE
        libs::trace
)
if(WIN32)
    target_link_libraries(rest_api PRIVATE ws2_32)
endif()
