#include <catch_amalgamated.hpp>

import ember.animation;
import ember.common;
import ember.core;
import ember.ecs;
import std;

using ember::Rect;
using ember::Vec2;
using ember::animation::AnimationFinished;
using ember::animation::AnimationPlugin;
using ember::animation::TweenFinished;
using ember::core::Application;
using ember::core::EventBus;
using ember::core::Seconds;
using ember::ecs::Entity;
using ember::ecs::Sprite;
using ember::ecs::SpriteAnimation;
using ember::ecs::Transform;
using ember::ecs::Tweens;

namespace
{

// Frame time that is exact in binary, so the tests have no rounding error.
constexpr Seconds frame{0.25f};

Entity add_animated_sprite(Application& app, bool is_looping)
{
    const Entity entity = app.world().create();
    app.world().add<Sprite>(entity);
    app.world().add<SpriteAnimation>(
        entity, {.clips = {ember::animation::grid_clip({.name = "flash",
                                                        .frame_size = {8.0f, 8.0f},
                                                        .columns = 4,
                                                        .frame_count = 3,
                                                        .frame_duration = frame,
                                                        .is_looping = is_looping})}});
    return entity;
}

} // namespace

TEST_CASE("the plugin shows the frame of the clip that is due")
{
    Application app;
    app.add_plugin(AnimationPlugin{});
    const Entity entity = add_animated_sprite(app, true);

    app.update(frame);
    CHECK(app.world().get<Sprite>(entity).source == Rect{{8.0f, 0.0f}, {8.0f, 8.0f}});

    app.update(frame);
    app.update(frame);
    CHECK(app.world().get<Sprite>(entity).source == Rect{{0.0f, 0.0f}, {8.0f, 8.0f}});
}

TEST_CASE("a paused animation keeps its frame")
{
    Application app;
    app.add_plugin(AnimationPlugin{});
    const Entity entity = add_animated_sprite(app, true);
    app.world().get<SpriteAnimation>(entity).is_playing = false;

    app.update(frame);
    app.update(frame);

    CHECK(app.world().get<SpriteAnimation>(entity).time == Seconds{});
    CHECK(app.world().get<Sprite>(entity).source == Rect{{0.0f, 0.0f}, {8.0f, 8.0f}});
}

TEST_CASE("the end of a clip that does not loop is published once")
{
    Application app;
    app.add_plugin(AnimationPlugin{});
    const Entity entity = add_animated_sprite(app, false);

    std::vector<AnimationFinished> finished{};
    for (int update = 0; update < 6; ++update)
    {
        app.update(frame);
        const auto events = app.world().resource<EventBus>().read<AnimationFinished>();
        finished.insert(finished.end(), events.begin(), events.end());
    }

    REQUIRE(finished.size() == 1);
    CHECK(finished[0].entity == entity);
    CHECK(finished[0].clip == "flash");
    CHECK(app.world().get<Sprite>(entity).source == Rect{{16.0f, 0.0f}, {8.0f, 8.0f}});
}

TEST_CASE("an animation without the clip it names leaves the sprite alone")
{
    Application app;
    app.add_plugin(AnimationPlugin{});
    const Entity entity = add_animated_sprite(app, true);
    app.world().get<SpriteAnimation>(entity).clip = "missing";
    app.world().get<Sprite>(entity).source = {{1.0f, 2.0f}, {3.0f, 4.0f}};

    app.update(frame);

    CHECK(app.world().get<Sprite>(entity).source == Rect{{1.0f, 2.0f}, {3.0f, 4.0f}});
}

TEST_CASE("the plugin runs tweens and removes those that finish")
{
    Application app;
    app.add_plugin(AnimationPlugin{});
    const Entity entity = app.world().create();
    app.world().add<Transform>(entity);
    ember::animation::move_to(
        app.world(), entity, {100.0f, 0.0f},
        {.duration = Seconds{0.5f}, .easing = ember::ecs::Easing::Linear, .name = "slide"});

    app.update(frame);
    CHECK(app.world().get<Transform>(entity).position == Vec2{50.0f, 0.0f});

    app.update(frame);
    CHECK(app.world().get<Transform>(entity).position == Vec2{100.0f, 0.0f});
    CHECK(app.world().get<Tweens>(entity).active.empty());

    app.update(frame);
    const auto finished = app.world().resource<EventBus>().read<TweenFinished>();
    REQUIRE(finished.size() == 1);
    CHECK(finished[0].entity == entity);
    CHECK(finished[0].name == "slide");
}
