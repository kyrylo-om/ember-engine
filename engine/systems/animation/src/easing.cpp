module ember.animation;

import ember.ecs;
import std;

namespace ember::animation
{

namespace
{

constexpr float pi = std::numbers::pi_v<float>;

// How far BackOut overshoots; this value overshoots by about 10 %, the usual choice.
constexpr float back_overshoot = 1.70158f;
// Length of one swing of ElasticOut, as a part of the whole time.
constexpr float elastic_period = 0.3f;
// How fast the swings of ElasticOut die down: they shrink by 2^-10 over the whole time.
constexpr float elastic_decay = 10.0f;

// BounceOut is a ball that falls, then bounces three times. The fall is half a parabola that
// reaches 1 after 1 / 2.75 of the time; every bounce is a parabola from 1 back to 1, half as
// long and so a quarter as high as the one before, the first as long as the fall.
constexpr float bounce_time_units = 2.75f;
constexpr float bounce_curvature = bounce_time_units * bounce_time_units;
constexpr int bounce_count = 3;

float bounce_out(float t)
{
    float start = 1.0f / bounce_time_units;
    if (t < start)
    {
        return bounce_curvature * t * t;
    }
    float length = 1.0f / bounce_time_units;
    for (int bounce = 1; bounce < bounce_count; ++bounce)
    {
        if (t < start + length)
        {
            break;
        }
        start += length;
        length /= 2.0f;
    }
    const float half = length / 2.0f;
    const float from_top = t - (start + half);
    return 1.0f - bounce_curvature * (half * half - from_top * from_top);
}

// Mirrors a curve that starts slowly, so the change ends slowly instead
template <typename Curve>
float out(Curve curve, float t)
{
    return 1.0f - curve(1.0f - t);
}

// Runs a slow start in the first half and its mirror in the second half
template <typename Curve>
float in_out(Curve curve, float t)
{
    return t < 0.5f ? curve(2.0f * t) / 2.0f : 1.0f - curve(2.0f - 2.0f * t) / 2.0f;
}

float quad(float t)
{
    return t * t;
}

float cubic(float t)
{
    return t * t * t;
}

float sine(float t)
{
    return 1.0f - std::cos(t * pi / 2.0f);
}

} // namespace

float ease(ecs::Easing easing, float progress)
{
    const float t = std::clamp(progress, 0.0f, 1.0f);
    switch (easing)
    {
        case ecs::Easing::Linear:
            return t;
        case ecs::Easing::QuadIn:
            return quad(t);
        case ecs::Easing::QuadOut:
            return out(quad, t);
        case ecs::Easing::QuadInOut:
            return in_out(quad, t);
        case ecs::Easing::CubicIn:
            return cubic(t);
        case ecs::Easing::CubicOut:
            return out(cubic, t);
        case ecs::Easing::CubicInOut:
            return in_out(cubic, t);
        case ecs::Easing::SineIn:
            return sine(t);
        case ecs::Easing::SineOut:
            return out(sine, t);
        case ecs::Easing::SineInOut:
            return in_out(sine, t);
        case ecs::Easing::BackOut:
        {
            const float rest = t - 1.0f;
            return 1.0f + (back_overshoot + 1.0f) * rest * rest * rest +
                   back_overshoot * rest * rest;
        }
        case ecs::Easing::ElasticOut:
            if (t == 0.0f || t == 1.0f)
            {
                return t;
            }
            return std::pow(2.0f, -elastic_decay * t) *
                       std::sin((t - elastic_period / 4.0f) * 2.0f * pi / elastic_period) +
                   1.0f;
        case ecs::Easing::BounceOut:
            return bounce_out(t);
    }
    return t;
}

} // namespace ember::animation
