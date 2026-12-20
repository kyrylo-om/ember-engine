export module ember.animation:tweens;

import ember.common;
import ember.ecs;
import std;

export namespace ember::animation
{

/// How a tween that starts from the current value runs.
struct TweenOptions
{
    /// Time from the current value to the target value.
    std::chrono::duration<float> duration{0.3f};
    /// Time before the value starts to change.
    std::chrono::duration<float> delay{};
    /// Curve of the change.
    ecs::Easing easing = ecs::Easing::QuadOut;
    /// What the tween does after it reaches the target value.
    ecs::TweenRepeat repeat = ecs::TweenRepeat::Once;
    /// Name reported when the tween finishes.
    std::string name{};
};

/// Starts a tween on an entity, replacing a running tween that changes the same value.
/// @param world World with the entity.
/// @param entity Entity whose value changes; it gets a `Tweens` component if it has none.
/// @param tween The tween; its `time` is reset to 0.
/// @note Must not be called while iterating a view that contains `ecs::Tweens`.
void start_tween(ecs::World& world, ecs::Entity entity, ecs::Tween tween);

/// Moves an entity from where it is to a position.
/// @param world World with the entity.
/// @param entity Entity to move; must have an `ecs::Transform`.
/// @param position Target position in world units.
/// @param options Duration, delay, curve, repeat and name of the tween.
void move_to(ecs::World& world, ecs::Entity entity, Vec2 position,
             const TweenOptions& options = {});

/// Turns an entity from its rotation to an angle.
/// @param world World with the entity.
/// @param entity Entity to turn; must have an `ecs::Transform`.
/// @param rotation Target rotation in radians clockwise.
/// @param options Duration, delay, curve, repeat and name of the tween.
void rotate_to(ecs::World& world, ecs::Entity entity, float rotation,
               const TweenOptions& options = {});

/// Scales an entity from its scale to a factor.
/// @param world World with the entity.
/// @param entity Entity to scale; must have an `ecs::Transform`.
/// @param scale Target scale.
/// @param options Duration, delay, curve, repeat and name of the tween.
void scale_to(ecs::World& world, ecs::Entity entity, Vec2 scale, const TweenOptions& options = {});

/// Changes the tint of an entity's sprite from its tint to a color.
/// @param world World with the entity.
/// @param entity Entity to tint; must have an `ecs::Sprite`.
/// @param tint Target tint, for example a transparent color to fade the sprite out.
/// @param options Duration, delay, curve, repeat and name of the tween.
void tint_to(ecs::World& world, ecs::Entity entity, Color tint, const TweenOptions& options = {});

/// Stops every tween of an entity, leaving its values where they are.
/// @param world World with the entity.
/// @param entity Entity whose tweens stop. Nothing happens if it has none.
void stop_tweens(ecs::World& world, ecs::Entity entity);

/// Returns how far the value of a tween has changed at its current time.
/// @param tween The tween.
/// @return Part of the change after the curve: 0 at the start value and 1 at the end value.
///         Curves that overshoot go a little beyond 1.
float tween_progress(const ecs::Tween& tween);

/// Returns true if a tween that runs once has reached its end value.
/// @param tween The tween.
bool is_finished(const ecs::Tween& tween);

/// Applies the value of a tween at its current time to an entity's components.
/// @param tween The tween.
/// @param transform Transform of the entity; position, rotation and scale tweens do nothing
///                  without one.
/// @param sprite Sprite of the entity; tint tweens do nothing without one.
void apply(const ecs::Tween& tween, ecs::Transform* transform, ecs::Sprite* sprite);

} // namespace ember::animation
