#include <catch_amalgamated.hpp>

import ember.animation;
import ember.common;
import ember.ecs;
import std;

using ember::Rect;
using ember::Vec2;
using ember::animation::advance;
using ember::animation::clip_length;
using ember::animation::find_clip;
using ember::animation::frame_at;
using ember::animation::grid_clip;
using ember::ecs::AnimationClip;
using ember::ecs::SpriteAnimation;
using Seconds = std::chrono::duration<float>;

namespace
{

// Times that are exact in binary, so the tests have no rounding error
constexpr Seconds quarter{0.25f};

AnimationClip clip(std::string name, std::size_t frame_count, bool is_looping = true)
{
    return grid_clip({.name = std::move(name),
                      .frame_size = {16.0f, 16.0f},
                      .columns = 8,
                      .frame_count = frame_count,
                      .frame_duration = quarter,
                      .is_looping = is_looping});
}

SpriteAnimation animation_with(std::vector<AnimationClip> clips)
{
    return {.clips = std::move(clips)};
}

} // namespace

TEST_CASE("a grid clip counts its frames row by row")
{
    const AnimationClip run = grid_clip({.name = "run",
                                         .frame_size = {16.0f, 32.0f},
                                         .columns = 3,
                                         .first_frame = 2,
                                         .frame_count = 3,
                                         .origin = {100.0f, 0.0f}});

    REQUIRE(run.frames.size() == 3);
    CHECK(run.name == "run");
    CHECK(run.frames[0].source == Rect{{132.0f, 0.0f}, {16.0f, 32.0f}});
    CHECK(run.frames[1].source == Rect{{100.0f, 32.0f}, {16.0f, 32.0f}});
    CHECK(run.frames[2].source == Rect{{116.0f, 32.0f}, {16.0f, 32.0f}});
}

TEST_CASE("the length of a clip is the sum of its frames")
{
    CHECK(clip_length(clip("idle", 4)) == Seconds{1.0f});
    CHECK(clip_length(AnimationClip{}) == Seconds{});
}

TEST_CASE("the frame of a time is the one whose span contains it")
{
    const AnimationClip idle = clip("idle", 4);

    CHECK(frame_at(idle, Seconds{}) == 0);
    CHECK(frame_at(idle, Seconds{0.2f}) == 0);
    CHECK(frame_at(idle, quarter) == 1);
    CHECK(frame_at(idle, Seconds{0.9f}) == 3);
    CHECK(frame_at(idle, Seconds{5.0f}) == 3);
    CHECK(frame_at(idle, Seconds{-1.0f}) == 0);
}

TEST_CASE("clips are found by name and an empty name finds the first")
{
    const SpriteAnimation animation = animation_with({clip("idle", 2), clip("run", 4)});

    CHECK(find_clip(animation, "run") == &animation.clips[1]);
    CHECK(find_clip(animation, "") == &animation.clips[0]);
    CHECK(find_clip(animation, "jump") == nullptr);
    CHECK(find_clip(SpriteAnimation{}, "") == nullptr);
}

TEST_CASE("playing another clip starts it from the beginning")
{
    SpriteAnimation animation = animation_with({clip("idle", 2), clip("run", 4)});
    animation.clip = "idle";
    animation.time = quarter;
    animation.is_playing = false;

    REQUIRE(ember::animation::play(animation, "run"));

    CHECK(animation.clip == "run");
    CHECK(animation.time == Seconds{});
    CHECK(animation.is_playing);
}

TEST_CASE("playing the clip that already plays keeps its time")
{
    SpriteAnimation animation = animation_with({clip("run", 4)});
    animation.clip = "run";
    animation.time = quarter;

    REQUIRE(ember::animation::play(animation, "run"));

    CHECK(animation.time == quarter);
}

TEST_CASE("playing a clip the animation does not have changes nothing")
{
    SpriteAnimation animation = animation_with({clip("run", 4)});
    animation.clip = "run";

    CHECK_FALSE(ember::animation::play(animation, "fly"));
    CHECK(animation.clip == "run");
}

TEST_CASE("a looping clip starts again after its end")
{
    SpriteAnimation animation = animation_with({clip("run", 2)});

    CHECK_FALSE(advance(animation, Seconds{0.75f}));

    CHECK(animation.time == quarter);
}

TEST_CASE("a clip that does not loop stops on its end and reports it once")
{
    SpriteAnimation animation = animation_with({clip("die", 2, false)});

    CHECK_FALSE(advance(animation, quarter));
    CHECK(advance(animation, Seconds{0.5f}));
    CHECK(animation.time == Seconds{0.5f});
    CHECK_FALSE(advance(animation, quarter));
}

TEST_CASE("speed scales the time and a negative speed stands still")
{
    SpriteAnimation animation = animation_with({clip("run", 4)});
    animation.speed = 2.0f;

    advance(animation, quarter);
    CHECK(animation.time == Seconds{0.5f});

    animation.speed = -1.0f;
    advance(animation, quarter);
    CHECK(animation.time == Seconds{0.5f});
}
