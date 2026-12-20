#include <catch_amalgamated.hpp>

import ember.animation;
import ember.common;
import ember.ecs;
import std;

using ember::Color;
using ember::Vec2;
using ember::animation::apply;
using ember::animation::is_finished;
using ember::animation::tween_progress;
using ember::ecs::Easing;
using ember::ecs::Entity;
using ember::ecs::Sprite;
using ember::ecs::Transform;
using ember::ecs::Tween;
using ember::ecs::TweenRepeat;
using ember::ecs::Tweens;
using ember::ecs::World;
using Seconds = std::chrono::duration<float>;

namespace
{

Tween linear(TweenRepeat repeat = TweenRepeat::Once)
{
    return {.change = ember::ecs::PositionTween{{0.0f, 0.0f}, {100.0f, 0.0f}},
            .duration = Seconds{1.0f},
            .repeat = repeat};
}

Tween at(Tween tween, float seconds)
{
    tween.time = Seconds{seconds};
    return tween;
}

} // namespace

TEST_CASE("a tween holds its start value during its delay")
{
    Tween tween = linear();
    tween.delay = Seconds{0.5f};

    CHECK(tween_progress(at(tween, 0.25f)) == 0.0f);
    CHECK(tween_progress(at(tween, 1.0f)) == 0.5f);
}

TEST_CASE("a tween that runs once stops at its end value and finishes")
{
    CHECK(tween_progress(at(linear(), 0.5f)) == 0.5f);
    CHECK(tween_progress(at(linear(), 2.0f)) == 1.0f);
    CHECK_FALSE(is_finished(at(linear(), 0.5f)));
    CHECK(is_finished(at(linear(), 1.0f)));
}

TEST_CASE("a looping tween starts again from its start value")
{
    CHECK(tween_progress(at(linear(TweenRepeat::Loop), 1.25f)) == 0.25f);
    CHECK_FALSE(is_finished(at(linear(TweenRepeat::Loop), 5.0f)));
}

TEST_CASE("a ping-pong tween goes back to its start value")
{
    CHECK(tween_progress(at(linear(TweenRepeat::PingPong), 1.25f)) == 0.75f);
    CHECK(tween_progress(at(linear(TweenRepeat::PingPong), 2.25f)) == 0.25f);
    CHECK_FALSE(is_finished(at(linear(TweenRepeat::PingPong), 5.0f)));
}

TEST_CASE("a tween without duration jumps to its end value")
{
    Tween tween = linear();
    tween.duration = Seconds{};

    CHECK(tween_progress(tween) == 1.0f);
    CHECK(is_finished(tween));
}

TEST_CASE("tweens write their values to the transform and the sprite")
{
    Transform transform{};
    Sprite sprite{};

    apply(at(linear(), 0.5f), &transform, &sprite);
    apply({.change = ember::ecs::RotationTween{0.0f, 2.0f}, .time = Seconds{0.5f}}, &transform,
          &sprite);
    apply({.change = ember::ecs::ScaleTween{{1.0f, 1.0f}, {3.0f, 5.0f}}, .time = Seconds{0.5f}},
          &transform, &sprite);
    apply(
        {.change = ember::ecs::TintTween{{0, 0, 0, 0}, {200, 100, 50, 255}}, .time = Seconds{0.5f}},
        &transform, &sprite);

    CHECK(transform.position == Vec2{50.0f, 0.0f});
    CHECK(transform.rotation == 1.0f);
    CHECK(transform.scale == Vec2{2.0f, 3.0f});
    CHECK(sprite.tint == Color{100, 50, 25, 128});
}

TEST_CASE("an overshooting curve keeps the tint in its range")
{
    Sprite sprite{};

    apply({.change = ember::ecs::TintTween{{0, 0, 0, 0}, {255, 255, 255, 255}},
           .easing = Easing::BackOut,
           .time = Seconds{0.75f}},
          nullptr, &sprite);

    CHECK(sprite.tint == Color::white);
}

TEST_CASE("a tween starts from the current value")
{
    World world{};
    const Entity entity = world.create();
    world.add<Transform>(entity, {.position = {10.0f, 20.0f}});

    ember::animation::move_to(world, entity, {30.0f, 40.0f}, {.duration = Seconds{2.0f}});

    REQUIRE(world.has<Tweens>(entity));
    const Tween& tween = world.get<Tweens>(entity).active.at(0);
    const auto& change = std::get<ember::ecs::PositionTween>(tween.change);
    CHECK(change.from == Vec2{10.0f, 20.0f});
    CHECK(change.to == Vec2{30.0f, 40.0f});
    CHECK(tween.duration == Seconds{2.0f});
}

TEST_CASE("a new tween replaces the running tween of the same value")
{
    World world{};
    const Entity entity = world.create();
    world.add<Transform>(entity);
    world.add<Sprite>(entity);

    ember::animation::move_to(world, entity, {1.0f, 0.0f});
    ember::animation::tint_to(world, entity, Color::red);
    ember::animation::move_to(world, entity, {2.0f, 0.0f}, {.name = "second"});

    const std::vector<Tween>& active = world.get<Tweens>(entity).active;
    REQUIRE(active.size() == 2);
    CHECK(std::holds_alternative<ember::ecs::TintTween>(active[0].change));
    CHECK(active[1].name == "second");
}

TEST_CASE("stopping the tweens of an entity removes them")
{
    World world{};
    const Entity entity = world.create();
    world.add<Transform>(entity);
    ember::animation::scale_to(world, entity, {2.0f, 2.0f});
    ember::animation::rotate_to(world, entity, 1.0f);

    ember::animation::stop_tweens(world, entity);

    CHECK(world.get<Tweens>(entity).active.empty());
}
