add_library(ember_ecs STATIC)
add_library(ember::ecs ALIAS ember_ecs)

target_sources(ember_ecs
    PUBLIC
        FILE_SET CXX_MODULES FILES
            ecs.cppm
            commands.cppm
            entity.cppm
            registry.cppm
            storage.cppm
            view.cppm
            world.cppm
            components/components.cppm
            components/camera.cppm
            components/collider.cppm
            components/emitter.cppm
            components/name.cppm
            components/parallax.cppm
            components/rigid_body.cppm
            components/sprite.cppm
            components/sprite_animation.cppm
            components/transform.cppm
            components/tween.cppm
            components/velocity.cppm
    PRIVATE
        src/commands.cpp
        src/registry.cpp
        src/world.cpp
)

target_link_libraries(ember_ecs PUBLIC ember_options ember::common)

ember_enable_warnings(ember_ecs)

ember_add_tests(ecs
    tests/commands_test.cpp
    tests/registry_test.cpp
    tests/view_test.cpp
    tests/world_test.cpp
)
