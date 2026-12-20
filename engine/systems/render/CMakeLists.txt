add_library(ember_render STATIC)
add_library(ember::render ALIAS ember_render)

target_sources(ember_render
    PUBLIC
        FILE_SET CXX_MODULES FILES
            render.cppm
            active_camera.cppm
            culling.cppm
            draw_list.cppm
            parallax.cppm
            shape_queue.cppm
    PRIVATE
        src/active_camera.cpp
        src/culling.cpp
        src/draw_list.cpp
        src/make_view.cpp
        src/parallax.cpp
        src/render_plugin.cpp
        src/shape_queue.cpp
)

target_link_libraries(ember_render PUBLIC ember_options ember::platform)

ember_enable_warnings(ember_render)

ember_add_tests(render
    tests/culling_test.cpp
    tests/draw_list_test.cpp
    tests/make_view_test.cpp
    tests/parallax_test.cpp
    tests/shape_queue_test.cpp
)
