#include <catch_amalgamated.hpp>

import ember.animation;
import ember.ecs;
import std;

using ember::animation::ease;
using ember::ecs::Easing;

namespace
{

constexpr std::array all_curves{
    Easing::Linear,   Easing::QuadIn,     Easing::QuadOut,  Easing::QuadInOut, Easing::CubicIn,
    Easing::CubicOut, Easing::CubicInOut, Easing::SineIn,   Easing::SineOut,   Easing::SineInOut,
    Easing::BackOut,  Easing::ElasticOut, Easing::BounceOut};

constexpr float tolerance = 1e-5f;

} // namespace

TEST_CASE("every curve starts at 0 and ends at 1")
{
    for (const Easing easing : all_curves)
    {
        INFO("curve " << static_cast<int>(easing));
        CHECK(ease(easing, 0.0f) == Catch::Approx(0.0f).margin(tolerance));
        CHECK(ease(easing, 1.0f) == Catch::Approx(1.0f).margin(tolerance));
    }
}

TEST_CASE("progress outside the time is clamped")
{
    CHECK(ease(Easing::QuadOut, -1.0f) == 0.0f);
    CHECK(ease(Easing::QuadOut, 2.0f) == 1.0f);
}

TEST_CASE("in curves start slowly and out curves end slowly")
{
    CHECK(ease(Easing::Linear, 0.25f) == 0.25f);
    CHECK(ease(Easing::QuadIn, 0.25f) < 0.25f);
    CHECK(ease(Easing::CubicIn, 0.25f) < ease(Easing::QuadIn, 0.25f));
    CHECK(ease(Easing::SineIn, 0.25f) < 0.25f);
    CHECK(ease(Easing::QuadOut, 0.25f) > 0.25f);
    CHECK(ease(Easing::CubicOut, 0.25f) > ease(Easing::QuadOut, 0.25f));
    CHECK(ease(Easing::SineOut, 0.25f) > 0.25f);
}

TEST_CASE("in-out curves are halfway at half the time")
{
    for (const Easing easing : {Easing::QuadInOut, Easing::CubicInOut, Easing::SineInOut})
    {
        CHECK(ease(easing, 0.5f) == Catch::Approx(0.5f));
        CHECK(ease(easing, 0.25f) < 0.25f);
        CHECK(ease(easing, 0.75f) > 0.75f);
    }
}

TEST_CASE("back and elastic curves overshoot the end value")
{
    CHECK(ease(Easing::BackOut, 0.75f) > 1.0f);
    CHECK(ease(Easing::ElasticOut, 0.2f) > 1.0f);
}

TEST_CASE("the bounce curve touches the end value between its bounces")
{
    CHECK(ease(Easing::BounceOut, 1.0f / 2.75f) == Catch::Approx(1.0f));
    CHECK(ease(Easing::BounceOut, 2.0f / 2.75f) == Catch::Approx(1.0f));
    CHECK(ease(Easing::BounceOut, 1.5f / 2.75f) == Catch::Approx(0.75f));
    for (float t = 0.0f; t <= 1.0f; t += 0.01f)
    {
        CHECK(ease(Easing::BounceOut, t) <= 1.0f + tolerance);
    }
}
