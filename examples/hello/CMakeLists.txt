add_executable(hello main.cpp)
target_link_libraries(hello PRIVATE ember::render)
ember_enable_warnings(hello)
