export module ember.ecs:tween;

import ember.common;
import std;

export namespace ember::ecs
{

/// Curve that turns the progress of a tween in time into the progress of its value.
///
/// "In" curves start slowly, "Out" curves end slowly, "InOut" curves do both. `BackOut`
/// overshoots the end value a little and comes back to it, `ElasticOut` swings around it
/// and `BounceOut` bounces on it.
enum class Easing
{
    /// Changes the value at a constant speed.
    Linear,
    /// Starts slowly and speeds up.
    QuadIn,
    /// Starts fast and slows down.
    QuadOut,
    /// Starts and ends slowly.
    QuadInOut,
    /// Like `QuadIn`, more pronounced.
    CubicIn,
    /// Like `QuadOut`, more pronounced.
    CubicOut,
    /// Like `QuadInOut`, more pronounced.
    CubicInOut,
    /// Like `QuadIn`, softer.
    SineIn,
    /// Like `QuadOut`, softer.
    SineOut,
    /// Like `QuadInOut`, softer.
    SineInOut,
    /// Overshoots the end value a little and comes back to it.
    BackOut,
    /// Swings around the end value like a spring before it settles.
    ElasticOut,
    /// Bounces on the end value like a dropped ball.
    BounceOut
};

/// What a tween does after it reaches its end value.
enum class TweenRepeat
{
    /// Stops and is removed.
    Once,
    /// Starts again from the start value.
    Loop,
    /// Goes back to the start value, then forth again.
    PingPong
};

/// Moves `Transform::position` from one point to another.
struct PositionTween
{
    /// Position at the start, in world units.
    Vec2 from{};
    /// Position at the end, in world units.
    Vec2 to{};
};

/// Turns `Transform::rotation` from one angle to another.
struct RotationTween
{
    /// Rotation at the start, in radians clockwise.
    float from = 0.0f;
    /// Rotation at the end, in radians clockwise.
    float to = 0.0f;
};

/// Changes `Transform::scale` from one factor to another.
struct ScaleTween
{
    /// Scale at the start.
    Vec2 from{1.0f, 1.0f};
    /// Scale at the end.
    Vec2 to{1.0f, 1.0f};
};

/// Changes `Sprite::tint` from one color to another, for example to fade a sprite out.
struct TintTween
{
    /// Tint at the start.
    Color from = Color::white;
    /// Tint at the end.
    Color to = Color::white;
};

/// A change of one value of an entity over time.
struct Tween
{
    /// The value that changes, with its start and end.
    std::variant<PositionTween, RotationTween, ScaleTween, TintTween> change{};
    /// Time from the start value to the end value; for `TweenRepeat::PingPong`, one way.
    std::chrono::duration<float> duration{1.0f};
    /// Time before the value starts to change. Meanwhile the value is held at the start.
    std::chrono::duration<float> delay{};
    /// Curve of the change.
    Easing easing = Easing::Linear;
    /// What the tween does after it reaches its end value.
    TweenRepeat repeat = TweenRepeat::Once;
    /// Name that the game gives the tween; it is reported when the tween finishes.
    std::string name{};
    /// Time since the tween started, including the delay.
    std::chrono::duration<float> time{};
};

/// Tweens that change the `Transform` and the `Sprite` of their entity.
///
/// Tweens are short-lived, so this component is not in the `ComponentRegistry`: scenes do
/// not save it and the inspector does not show it.
struct Tweens
{
    /// Running tweens; a tween that runs once is removed when it finishes.
    std::vector<Tween> active{};
};

} // namespace ember::ecs
