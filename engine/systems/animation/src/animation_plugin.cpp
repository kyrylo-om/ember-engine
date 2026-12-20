module ember.animation;

import ember.core;
import ember.ecs;
import std;

namespace ember::animation
{

namespace
{

void animate_sprites(ecs::World& world)
{
    const core::Seconds delta = world.resource<core::Time>().delta;
    core::EventBus& events = world.resource<core::EventBus>();
    for (auto [entity, animation, sprite] : world.view<ecs::SpriteAnimation, ecs::Sprite>())
    {
        // An animation without the clip it names leaves the sprite as it is
        const ecs::AnimationClip* clip = find_clip(animation, animation.clip);
        if (clip == nullptr || clip->frames.empty())
        {
            continue;
        }
        if (animation.is_playing && advance(animation, delta))
        {
            events.publish(AnimationFinished{entity, clip->name});
        }
        sprite.source = clip->frames[frame_at(*clip, animation.time)].source;
    }
}

void run_tweens(ecs::World& world)
{
    const core::Seconds delta = world.resource<core::Time>().delta;
    core::EventBus& events = world.resource<core::EventBus>();
    for (auto [entity, tweens] : world.view<ecs::Tweens>())
    {
        ecs::Transform* transform = world.try_get<ecs::Transform>(entity);
        ecs::Sprite* sprite = world.try_get<ecs::Sprite>(entity);
        for (ecs::Tween& tween : tweens.active)
        {
            tween.time += delta;
            apply(tween, transform, sprite);
            if (is_finished(tween))
            {
                events.publish(TweenFinished{entity, tween.name});
            }
        }
        std::erase_if(tweens.active, is_finished);
    }
}

} // namespace

void AnimationPlugin::build(core::Application& app) const
{
    app.add_system(core::Stage::PostUpdate, "animate_sprites", animate_sprites,
                   core::Access{}
                       .reads<core::Time, core::EventBus>()
                       .writes<ecs::SpriteAnimation, ecs::Sprite>());
    app.add_system(core::Stage::PostUpdate, "run_tweens", run_tweens,
                   core::Access{}
                       .reads<core::Time, core::EventBus>()
                       .writes<ecs::Tweens, ecs::Transform, ecs::Sprite>());
}

} // namespace ember::animation
