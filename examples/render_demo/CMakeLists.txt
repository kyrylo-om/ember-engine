add_executable(render_demo main.cpp)
target_link_libraries(render_demo PRIVATE ember::animation ember::assets ember::debug ember::render)
ember_enable_warnings(render_demo)
