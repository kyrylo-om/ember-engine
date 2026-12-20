add_library(ember_animation STATIC)
add_library(ember::animation ALIAS ember_animation)

target_sources(ember_animation
    PUBLIC
        FILE_SET CXX_MODULES FILES
            animation.cppm
            clips.cppm
            easing.cppm
            tweens.cppm
    PRIVATE
        src/animation_plugin.cpp
        src/clips.cpp
        src/easing.cpp
        src/tweens.cpp
)

target_link_libraries(ember_animation PUBLIC ember_options ember::core)

ember_enable_warnings(ember_animation)

ember_add_tests(animation
    tests/animation_test.cpp
    tests/clips_test.cpp
    tests/easing_test.cpp
    tests/tweens_test.cpp
)
