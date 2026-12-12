add_executable(Figures2D main.cpp)
target_link_libraries(Figures2D
    PRIVATE
        libs::rest_api
        libs::trace
)
