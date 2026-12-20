export module ember.ecs:sprite_animation;

import ember.common;
import std;

export namespace ember::ecs
{

/// One image of an animation: a part of the sprite's texture, shown for some time.
struct AnimationFrame
{
    /// Part of the texture to show, in pixels from its top-left corner; it becomes
    /// `Sprite::source`.
    Rect source{};
    /// How long the frame is shown at speed 1.
    std::chrono::duration<float> duration{0.1f};

    /// Compares two frames field by field.
    constexpr bool operator==(const AnimationFrame&) const = default;
};

/// A named sequence of frames, such as "run" or "jump".
struct AnimationClip
{
    /// Name by which the clip is played.
    std::string name{};
    /// Frames in the order they are shown.
    std::vector<AnimationFrame> frames{};
    /// Whether the clip starts again after its last frame; otherwise it stops on that frame.
    bool is_looping = true;
};

/// Plays animation clips on the `Sprite` of its entity by changing `Sprite::source`.
///
/// Every frame the animation system advances `time` and shows the frame of the clip that is
/// due at that time. `animation::play()` switches to another clip from its start; changing
/// `clip` directly keeps `time`.
struct SpriteAnimation
{
    /// Clips the entity can play.
    std::vector<AnimationClip> clips{};
    /// Name of the clip being played; an empty name plays the first clip.
    std::string clip{};
    /// Position in the clip, from 0 to the length of the clip at speed 1.
    std::chrono::duration<float> time{};
    /// Factor for the speed of playback: 2 plays twice as fast, 0 stands still. Negative
    /// values stand still too.
    float speed = 1.0f;
    /// Whether the clip plays; a paused clip keeps showing its current frame.
    bool is_playing = true;
};

} // namespace ember::ecs
