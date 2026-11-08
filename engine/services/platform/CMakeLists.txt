add_library(ember_platform STATIC)
add_library(ember::platform ALIAS ember_platform)

target_sources(ember_platform
    PUBLIC
        FILE_SET CXX_MODULES FILES
            platform.cppm
            audio.cppm
            graphics.cppm
            image.cppm
            input.cppm
            platform_error.cppm
            resource_table.cppm
            window.cppm
    PRIVATE
        src/audio.cpp
        src/graphics.cpp
        src/image.cpp
        src/input.cpp
        src/input_poll.cpp
        src/platform_plugin.cpp
        src/window.cpp
)

# Not part of the public file set, because this partition imports Raylib.
target_sources(ember_platform
    PRIVATE
        FILE_SET platform_internal TYPE CXX_MODULES FILES
            src/native.cppm
)

# Raylib is private: the interfaces do not import it, only the implementation does.
target_link_libraries(ember_platform
    PUBLIC
        ember::core
    PRIVATE
        raylib_cpp_modules
)

ember_enable_warnings(ember_platform)

ember_add_tests(platform
    tests/graphics_test.cpp
    tests/image_test.cpp
    tests/input_test.cpp
    tests/resource_table_test.cpp
)
