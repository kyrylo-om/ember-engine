#include <catch_amalgamated.hpp>

import ember.common;
import ember.render;
import std;

using ember::Color;
using ember::render::LineShape;
using ember::render::RectShape;
using ember::render::Shape;
using ember::render::ShapeQueue;

TEST_CASE("shapes are kept in the order they were added")
{
    ShapeQueue queue{};
    queue.add(Shape{RectShape{}, Color::red, 1});
    queue.add(Shape{LineShape{}, Color::blue, 0});

    REQUIRE(queue.shapes().size() == 2);
    CHECK(queue.shapes()[0].color == Color::red);
    CHECK(queue.shapes()[1].color == Color::blue);
}

TEST_CASE("clearing the queue removes all shapes")
{
    ShapeQueue queue{};
    queue.add(Shape{});

    queue.clear();

    CHECK(queue.shapes().empty());
}
