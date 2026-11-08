#include <catch_amalgamated.hpp>

import ember.common;
import ember.ecs;
import ember.platform;
import ember.render;
import std;

using ember::Vec2;
using ember::ecs::Camera;
using ember::platform::View;
using ember::platform::world_to_screen;
using ember::render::make_view;

TEST_CASE("a camera shows its position in the center of the window")
{
    const View view = make_view(Camera{.position = {50.0f, 60.0f}}, {800.0f, 600.0f});

    CHECK(world_to_screen(view, {50.0f, 60.0f}) == Vec2{400.0f, 300.0f});
}

TEST_CASE("a view takes zoom and rotation from the camera")
{
    const View view = make_view(Camera{.zoom = 2.0f, .rotation = 0.5f}, {800.0f, 600.0f});

    CHECK(view.zoom == 2.0f);
    CHECK(view.rotation == 0.5f);
}
