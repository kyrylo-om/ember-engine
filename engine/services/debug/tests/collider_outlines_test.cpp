#include <catch_amalgamated.hpp>

import ember.common;
import ember.debug;
import ember.ecs;
import std;

using Catch::Matchers::WithinAbs;
using ember::Vec2;
using ember::debug::box_corners;
using ember::debug::collider_center;
using ember::ecs::Collider;
using ember::ecs::Transform;

namespace
{

constexpr float tolerance = 0.001f;
constexpr float quarter_turn = std::numbers::pi_v<float> / 2.0f;

void check_near(Vec2 actual, Vec2 expected)
{
    CHECK_THAT(actual.x, WithinAbs(expected.x, tolerance));
    CHECK_THAT(actual.y, WithinAbs(expected.y, tolerance));
}

} // namespace

TEST_CASE("the center of a collider is the position moved by the offset")
{
    const Transform transform{.position = {100.0f, 50.0f}};
    const Collider collider{.offset = {10.0f, -5.0f}};

    check_near(collider_center(transform, collider), {110.0f, 45.0f});
}

TEST_CASE("the offset of a collider turns clockwise with the rotation")
{
    const Transform transform{.position = {100.0f, 50.0f}, .rotation = quarter_turn};
    const Collider collider{.offset = {10.0f, 0.0f}};

    check_near(collider_center(transform, collider), {100.0f, 60.0f});
}

TEST_CASE("the corners of a box surround its center")
{
    const Transform transform{.position = {100.0f, 50.0f}};
    const Collider collider{.size = {20.0f, 10.0f}};

    const std::array<Vec2, 4> corners = box_corners(transform, collider);

    check_near(corners[0], {90.0f, 45.0f});
    check_near(corners[1], {110.0f, 45.0f});
    check_near(corners[2], {110.0f, 55.0f});
    check_near(corners[3], {90.0f, 55.0f});
}

TEST_CASE("the corners of a box turn with the rotation")
{
    const Transform transform{.rotation = quarter_turn};
    const Collider collider{.size = {20.0f, 10.0f}};

    const std::array<Vec2, 4> corners = box_corners(transform, collider);

    check_near(corners[0], {5.0f, -10.0f});
    check_near(corners[1], {5.0f, 10.0f});
    check_near(corners[2], {-5.0f, 10.0f});
    check_near(corners[3], {-5.0f, -10.0f});
}

TEST_CASE("the scale of the transform does not change a box")
{
    const Transform transform{.scale = {3.0f, 3.0f}};
    const Collider collider{.size = {20.0f, 10.0f}};

    const std::array<Vec2, 4> corners = box_corners(transform, collider);

    check_near(corners[0], {-10.0f, -5.0f});
    check_near(corners[2], {10.0f, 5.0f});
}
