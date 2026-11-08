// Covers what works without a window: the view conversions and the checks done before anything
// reaches the graphics card. Drawing itself is tried out in examples/platform_demo.
#include <catch_amalgamated.hpp>

import ember.common;
import ember.platform;
import std;

using Catch::Approx;
using ember::Color;
using ember::Handle;
using ember::Texture;
using ember::Vec2;
using ember::platform::Graphics;
using ember::platform::Image;
using ember::platform::PlatformError;
using ember::platform::screen_to_world;
using ember::platform::View;
using ember::platform::world_to_screen;

TEST_CASE("the view target appears at the view offset")
{
    const View view{.target = {100.0f, 50.0f}, .offset = {400.0f, 300.0f}};

    CHECK(world_to_screen(view, {100.0f, 50.0f}) == Vec2{400.0f, 300.0f});
}

TEST_CASE("zoom scales the distance from the target")
{
    const View view{.target = {0.0f, 0.0f}, .offset = {400.0f, 300.0f}, .zoom = 2.0f};

    CHECK(world_to_screen(view, {10.0f, 5.0f}) == Vec2{420.0f, 310.0f});
}

TEST_CASE("a positive view rotation turns the world clockwise on the screen")
{
    const View view{.rotation = std::numbers::pi_v<float> / 2.0f};

    const Vec2 screen = world_to_screen(view, {10.0f, 0.0f});

    // y points down, so clockwise takes the positive x axis to the positive y axis.
    CHECK(screen.x == Approx(0.0f).margin(0.001f));
    CHECK(screen.y == Approx(10.0f));
}

TEST_CASE("screen_to_world undoes world_to_screen")
{
    const View view{
        .target = {30.0f, -20.0f}, .offset = {640.0f, 360.0f}, .zoom = 1.5f, .rotation = 0.7f};
    const Vec2 point{123.0f, 45.0f};

    const Vec2 result = screen_to_world(view, world_to_screen(view, point));

    CHECK(result.x == Approx(point.x));
    CHECK(result.y == Approx(point.y));
}

TEST_CASE("an image with a wrong pixel count does not become a texture")
{
    Graphics graphics{};
    const Image image{2, 2, std::vector<Color>(3)};

    const auto texture = graphics.create_texture(image);

    REQUIRE_FALSE(texture.has_value());
    CHECK(texture.error() == PlatformError::InvalidData);
}

TEST_CASE("an empty image does not become a texture")
{
    Graphics graphics{};

    CHECK_FALSE(graphics.create_texture(Image{}).has_value());
}

TEST_CASE("a null texture handle has no size")
{
    const Graphics graphics{};

    CHECK_FALSE(graphics.texture_size(Handle<Texture>{}).has_value());
}
