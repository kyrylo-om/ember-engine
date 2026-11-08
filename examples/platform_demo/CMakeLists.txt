add_executable(platform_demo main.cpp)
target_link_libraries(platform_demo PRIVATE ember::debug ember::render)
ember_enable_warnings(platform_demo)
