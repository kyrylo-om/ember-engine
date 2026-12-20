#include <catch_amalgamated.hpp>

import ember.common;
import ember.ecs;
import ember.render;
import std;

using ember::Color;
using ember::Vec2;
using ember::ecs::Parallax;
using ember::render::CircleShape;
using ember::render::LineShape;
using ember::render::moved;
using ember::render::parallax_offset;
using ember::render::RectShape;
using ember::render::Shape;

TEST_CASE("a parallax of depth 1 does not shift anything")
{
    CHECK(parallax_offset(Parallax{.origin = {5.0f, 6.0f}}, {300.0f, -40.0f}) == Vec2{});
}

TEST_CASE("a parallax of depth 0 follows the camera")
{
    CHECK(parallax_offset(Parallax{.depth = 0.0f}, {300.0f, -40.0f}) == Vec2{300.0f, -40.0f});
}

TEST_CASE("a far layer follows the camera in part, a near one moves against it")
{
    CHECK(parallax_offset(Parallax{.depth = 0.25f}, {100.0f, 20.0f}) == Vec2{75.0f, 15.0f});
    CHECK(parallax_offset(Parallax{.depth = 1.5f}, {100.0f, 20.0f}) == Vec2{-50.0f, -10.0f});
}

TEST_CASE("nothing is shifted when the camera is at the origin of the parallax")
{
    const Parallax parallax{.depth = 0.25f, .origin = {100.0f, 20.0f}};

    CHECK(parallax_offset(parallax, {100.0f, 20.0f}) == Vec2{});
    CHECK(parallax_offset(parallax, {140.0f, 20.0f}) == Vec2{30.0f, 0.0f});
}

TEST_CASE("moving a shape moves every point and keeps the rest")
{
    const Vec2 offset{10.0f, -5.0f};

    const Shape rect =
        moved({.geometry = RectShape{.rect = {{1.0f, 2.0f}, {3.0f, 4.0f}}, .outline = 2.0f},
               .color = Color::red,
               .layer = 7},
              offset);
    const Shape circle =
        moved({.geometry = CircleShape{.center = {1.0f, 2.0f}, .radius = 3.0f}}, offset);
    const Shape line =
        moved({.geometry = LineShape{.from = {1.0f, 2.0f}, .to = {3.0f, 4.0f}}}, offset);

    CHECK(std::get<RectShape>(rect.geometry).rect.position == Vec2{11.0f, -3.0f});
    CHECK(std::get<RectShape>(rect.geometry).rect.size == Vec2{3.0f, 4.0f});
    CHECK(std::get<RectShape>(rect.geometry).outline == 2.0f);
    CHECK(rect.color == Color::red);
    CHECK(rect.layer == 7);
    CHECK(std::get<CircleShape>(circle.geometry).center == Vec2{11.0f, -3.0f});
    CHECK(std::get<CircleShape>(circle.geometry).radius == 3.0f);
    CHECK(std::get<LineShape>(line.geometry).from == Vec2{11.0f, -3.0f});
    CHECK(std::get<LineShape>(line.geometry).to == Vec2{13.0f, -1.0f});
}
