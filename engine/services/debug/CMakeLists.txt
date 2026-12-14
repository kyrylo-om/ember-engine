add_library(ember_debug STATIC)
add_library(ember::debug ALIAS ember_debug)

target_sources(ember_debug
    PUBLIC
        FILE_SET CXX_MODULES FILES
            debug.cppm
            collider_outlines.cppm
            console.cppm
            debug_overlay.cppm
            inspector.cppm
    PRIVATE
        src/collider_outlines.cpp
        src/console.cpp
        src/debug_overlay.cpp
        src/debug_plugin.cpp
        src/inspector.cpp
)

# raygui's implementation lives in its header and is compiled in this one file.
set_source_files_properties(src/debug_overlay.cpp
    PROPERTIES COMPILE_DEFINITIONS RAYGUI_IMPLEMENTATION)

target_link_libraries(ember_debug
    PUBLIC
        ember::platform
    PRIVATE
        ember_raygui
)

ember_enable_warnings(ember_debug)

ember_add_tests(debug
    tests/collider_outlines_test.cpp
    tests/console_test.cpp
    tests/debug_plugin_test.cpp
    tests/debug_overlay_test.cpp
    tests/inspector_test.cpp
)
