export module ember.animation:clips;

import ember.common;
import ember.ecs;
import std;

export namespace ember::animation
{

/// A clip whose frames lie next to each other on a grid in a sprite sheet.
///
/// Frames are counted row by row from the top-left frame of the grid: with 4 columns, frame
/// 5 is the second frame of the second row.
struct GridClip
{
    /// Name by which the clip is played.
    std::string name{};
    /// Size of one frame in pixels.
    Vec2 frame_size{};
    /// Number of frames in one row of the grid.
    std::size_t columns = 1;
    /// Number of the first frame of the clip.
    std::size_t first_frame = 0;
    /// Number of frames in the clip.
    std::size_t frame_count = 1;
    /// How long every frame is shown at speed 1.
    std::chrono::duration<float> frame_duration{0.1f};
    /// Whether the clip starts again after its last frame.
    bool is_looping = true;
    /// Top-left corner of the grid in the texture, in pixels.
    Vec2 origin{};
};

/// Creates a clip from frames on a grid.
/// @param grid Where the frames are and how long they are shown.
/// @return The clip with one frame for every cell from `first_frame` on.
ecs::AnimationClip grid_clip(const GridClip& grid);

/// Returns the length of a clip at speed 1: the sum of the durations of its frames.
/// @param clip The clip.
/// @return Length of the clip; 0 for a clip without frames.
std::chrono::duration<float> clip_length(const ecs::AnimationClip& clip);

/// Returns the frame that a clip shows at a time.
/// @param clip The clip; must have at least one frame.
/// @param time Position in the clip at speed 1. Times before the start show the first frame,
///             times after the end the last frame.
/// @return Index of the frame in `clip.frames`.
std::size_t frame_at(const ecs::AnimationClip& clip, std::chrono::duration<float> time);

/// Returns the clip of an animation that has a name.
/// @param animation The animation with the clips.
/// @param name Name of the clip; an empty name finds the first clip.
/// @return The clip, or nullptr if the animation has no clip with this name.
const ecs::AnimationClip* find_clip(const ecs::SpriteAnimation& animation, std::string_view name);

/// Plays a clip from its start, unless it is already the clip of the animation.
///
/// Calling it every frame with the same name, for example while a character runs, keeps the
/// clip going instead of restarting it.
/// @param animation The animation to change.
/// @param clip Name of the clip to play.
/// @return False if the animation has no clip with this name; the animation is then left
///         unchanged.
[[nodiscard]] bool play(ecs::SpriteAnimation& animation, std::string_view clip);

/// Advances an animation by a time, as the animation system does every frame.
/// @param animation The animation to advance; its clip must exist.
/// @param delta Time that has passed, multiplied by `SpriteAnimation::speed`.
/// @return True if a clip that does not loop has reached its end during this time.
bool advance(ecs::SpriteAnimation& animation, std::chrono::duration<float> delta);

} // namespace ember::animation
