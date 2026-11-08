#include <catch_amalgamated.hpp>

import ember.common;
import ember.ecs;
import ember.platform;
import ember.render;
import std;

using Catch::Approx;
using ember::Rect;
using ember::Vec2;
using ember::ecs::Transform;
using ember::platform::View;
using ember::render::overlaps;
using ember::render::sprite_bounds;
using ember::render::visible_area;

namespace
{

constexpr float quarter_turn = std::numbers::pi_v<float> / 2.0f;

} // namespace

TEST_CASE("rectangles that overlap or touch are detected")
{
    const Rect rect{{0.0f, 0.0f}, {10.0f, 10.0f}};

    CHECK(overlaps(rect, {{5.0f, 5.0f}, {10.0f, 10.0f}}));
    CHECK(overlaps(rect, {{10.0f, 0.0f}, {10.0f, 10.0f}}));
    CHECK(overlaps(rect, {{2.0f, 2.0f}, {1.0f, 1.0f}}));
}

TEST_CASE("separate rectangles do not overlap")
{
    const Rect rect{{0.0f, 0.0f}, {10.0f, 10.0f}};

    CHECK_FALSE(overlaps(rect, {{11.0f, 0.0f}, {10.0f, 10.0f}}));
    CHECK_FALSE(overlaps(rect, {{0.0f, -11.0f}, {10.0f, 10.0f}}));
}

TEST_CASE("sprite bounds are centered on the position")
{
    const Rect bounds = sprite_bounds(Transform{.position = {100.0f, 50.0f}}, {20.0f, 10.0f});

    CHECK(bounds.position == Vec2{90.0f, 45.0f});
    CHECK(bounds.size == Vec2{20.0f, 10.0f});
}

TEST_CASE("sprite bounds follow the scale, also when it mirrors the sprite")
{
    const Rect bounds = sprite_bounds(Transform{.scale = {-2.0f, 3.0f}}, {10.0f, 10.0f});

    CHECK(bounds.size == Vec2{20.0f, 30.0f});
}

TEST_CASE("sprite bounds contain the rotated sprite")
{
    const Rect bounds = sprite_bounds(Transform{.rotation = quarter_turn}, {20.0f, 10.0f});

    CHECK(bounds.size.x == Approx(10.0f));
    CHECK(bounds.size.y == Approx(20.0f));
}

TEST_CASE("the visible area is the screen around the target")
{
    const View view{.target = {100.0f, 100.0f}, .offset = {400.0f, 300.0f}};

    const Rect area = visible_area(view, {800.0f, 600.0f});

    CHECK(area.position == Vec2{-300.0f, -200.0f});
    CHECK(area.size == Vec2{800.0f, 600.0f});
}

TEST_CASE("zooming in makes the visible area smaller")
{
    const View view{.offset = {400.0f, 300.0f}, .zoom = 2.0f};

    const Rect area = visible_area(view, {800.0f, 600.0f});

    CHECK(area.size == Vec2{400.0f, 300.0f});
}

TEST_CASE("the visible area of a rotated view contains the rotated screen")
{
    const View view{.offset = {400.0f, 300.0f}, .rotation = quarter_turn};

    const Rect area = visible_area(view, {800.0f, 600.0f});

    CHECK(area.size.x == Approx(600.0f));
    CHECK(area.size.y == Approx(800.0f));
}
