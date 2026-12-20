module ember.animation;

import ember.common;
import ember.ecs;
import std;

namespace ember::animation
{

namespace
{

constexpr float max_channel = 255.0f;

template <typename Change>
ecs::Tween make_tween(Change change, const TweenOptions& options)
{
    return {.change = change,
            .duration = options.duration,
            .delay = options.delay,
            .easing = options.easing,
            .repeat = options.repeat,
            .name = options.name};
}

Vec2 mix(Vec2 from, Vec2 to, float progress)
{
    return {std::lerp(from.x, to.x, progress), std::lerp(from.y, to.y, progress)};
}

// Curves that overshoot can take a channel past its range, so it is clamped
std::uint8_t mix(std::uint8_t from, std::uint8_t to, float progress)
{
    const float value = std::lerp(static_cast<float>(from), static_cast<float>(to), progress);
    return static_cast<std::uint8_t>(std::lround(std::clamp(value, 0.0f, max_channel)));
}

Color mix(Color from, Color to, float progress)
{
    return {mix(from.r, to.r, progress), mix(from.g, to.g, progress), mix(from.b, to.b, progress),
            mix(from.a, to.a, progress)};
}

} // namespace

void start_tween(ecs::World& world, ecs::Entity entity, ecs::Tween tween)
{
    tween.time = {};
    if (!world.has<ecs::Tweens>(entity))
    {
        world.add<ecs::Tweens>(entity);
    }
    std::vector<ecs::Tween>& active = world.get<ecs::Tweens>(entity).active;
    std::erase_if(active, [&tween](const ecs::Tween& running)
                  { return running.change.index() == tween.change.index(); });
    active.push_back(std::move(tween));
}

void move_to(ecs::World& world, ecs::Entity entity, Vec2 position, const TweenOptions& options)
{
    const Vec2 from = world.get<ecs::Transform>(entity).position;
    start_tween(world, entity, make_tween(ecs::PositionTween{from, position}, options));
}

void rotate_to(ecs::World& world, ecs::Entity entity, float rotation, const TweenOptions& options)
{
    const float from = world.get<ecs::Transform>(entity).rotation;
    start_tween(world, entity, make_tween(ecs::RotationTween{from, rotation}, options));
}

void scale_to(ecs::World& world, ecs::Entity entity, Vec2 scale, const TweenOptions& options)
{
    const Vec2 from = world.get<ecs::Transform>(entity).scale;
    start_tween(world, entity, make_tween(ecs::ScaleTween{from, scale}, options));
}

void tint_to(ecs::World& world, ecs::Entity entity, Color tint, const TweenOptions& options)
{
    const Color from = world.get<ecs::Sprite>(entity).tint;
    start_tween(world, entity, make_tween(ecs::TintTween{from, tint}, options));
}

void stop_tweens(ecs::World& world, ecs::Entity entity)
{
    if (ecs::Tweens* tweens = world.try_get<ecs::Tweens>(entity))
    {
        tweens->active.clear();
    }
}

float tween_progress(const ecs::Tween& tween)
{
    if (tween.time < tween.delay)
    {
        return ease(tween.easing, 0.0f);
    }
    if (tween.duration <= std::chrono::duration<float>::zero())
    {
        return ease(tween.easing, 1.0f);
    }

    const float elapsed = (tween.time - tween.delay) / tween.duration;
    float progress = 0.0f;
    switch (tween.repeat)
    {
        case ecs::TweenRepeat::Once:
            progress = std::min(elapsed, 1.0f);
            break;
        case ecs::TweenRepeat::Loop:
            progress = elapsed - std::floor(elapsed);
            break;
        case ecs::TweenRepeat::PingPong:
        {
            // Forth in even rounds, back in odd ones
            const float round_trip = std::fmod(elapsed, 2.0f);
            progress = round_trip <= 1.0f ? round_trip : 2.0f - round_trip;
            break;
        }
    }
    return ease(tween.easing, progress);
}

bool is_finished(const ecs::Tween& tween)
{
    return tween.repeat == ecs::TweenRepeat::Once && tween.time >= tween.delay + tween.duration;
}

void apply(const ecs::Tween& tween, ecs::Transform* transform, ecs::Sprite* sprite)
{
    const float progress = tween_progress(tween);
    if (const auto* position = std::get_if<ecs::PositionTween>(&tween.change))
    {
        if (transform != nullptr)
        {
            transform->position = mix(position->from, position->to, progress);
        }
    }
    else if (const auto* rotation = std::get_if<ecs::RotationTween>(&tween.change))
    {
        if (transform != nullptr)
        {
            transform->rotation = std::lerp(rotation->from, rotation->to, progress);
        }
    }
    else if (const auto* scale = std::get_if<ecs::ScaleTween>(&tween.change))
    {
        if (transform != nullptr)
        {
            transform->scale = mix(scale->from, scale->to, progress);
        }
    }
    else if (const auto* tint = std::get_if<ecs::TintTween>(&tween.change))
    {
        if (sprite != nullptr)
        {
            sprite->tint = mix(tint->from, tint->to, progress);
        }
    }
}

} // namespace ember::animation
