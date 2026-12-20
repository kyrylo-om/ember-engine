// Animation of sprites and values: plays the clips of SpriteAnimation components and runs the
// tweens of entities, with the curves and events that go with them.
export module ember.animation;

export import :clips;
export import :easing;
export import :tweens;

import ember.core;
import ember.ecs;
import std;

export namespace ember::animation
{

/// Published when a clip that does not loop reaches the end of its last frame.
struct AnimationFinished
{
    /// Entity whose animation finished.
    ecs::Entity entity{};
    /// Name of the clip that finished.
    std::string clip{};
};

/// Published when a tween that runs once reaches its end value.
struct TweenFinished
{
    /// Entity whose tween finished.
    ecs::Entity entity{};
    /// Name the game gave the tween.
    std::string name{};
};

/// Plays sprite animations and runs tweens in `Stage::PostUpdate`.
///
/// Every frame, each entity with an `ecs::SpriteAnimation` and an `ecs::Sprite` advances its
/// clip by the frame time and gets the source rectangle of the frame that is due. Each entity
/// with `ecs::Tweens` advances its tweens and writes their values to its `ecs::Transform`
/// and `ecs::Sprite`; tweens that run once are removed when they finish. The systems run
/// after the game logic of `Stage::Update`, so a clip played or a tween started there shows
/// in the same frame. Both systems declare their access, so they can run in parallel with
/// other systems that do not touch the same components.
///
/// When a clip that does not loop ends, an `AnimationFinished` event is published; when a
/// tween that runs once ends, a `TweenFinished` event. Both can be read in the next frame.
struct AnimationPlugin
{
    /// Adds the animation systems.
    /// @param app Application to add the systems to.
    void build(core::Application& app) const;
};

} // namespace ember::animation
