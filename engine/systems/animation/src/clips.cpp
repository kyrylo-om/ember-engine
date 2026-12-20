module ember.animation;

import ember.common;
import ember.ecs;
import std;

namespace ember::animation
{

ecs::AnimationClip grid_clip(const GridClip& grid)
{
    ecs::AnimationClip clip{.name = grid.name, .is_looping = grid.is_looping};
    clip.frames.reserve(grid.frame_count);
    const std::size_t columns = std::max<std::size_t>(grid.columns, 1);
    for (std::size_t frame = grid.first_frame; frame < grid.first_frame + grid.frame_count; ++frame)
    {
        const Vec2 cell{static_cast<float>(frame % columns), static_cast<float>(frame / columns)};
        clip.frames.push_back(
            {.source = {.position = grid.origin +
                                    Vec2{cell.x * grid.frame_size.x, cell.y * grid.frame_size.y},
                        .size = grid.frame_size},
             .duration = grid.frame_duration});
    }
    return clip;
}

std::chrono::duration<float> clip_length(const ecs::AnimationClip& clip)
{
    return std::ranges::fold_left(
        clip.frames, std::chrono::duration<float>{},
        [](std::chrono::duration<float> length, const ecs::AnimationFrame& frame)
        { return length + frame.duration; });
}

std::size_t frame_at(const ecs::AnimationClip& clip, std::chrono::duration<float> time)
{
    contract_assert(!clip.frames.empty());
    std::chrono::duration<float> frame_end{};
    for (std::size_t index = 0; index < clip.frames.size(); ++index)
    {
        frame_end += clip.frames[index].duration;
        if (time < frame_end)
        {
            return index;
        }
    }
    return clip.frames.size() - 1;
}

const ecs::AnimationClip* find_clip(const ecs::SpriteAnimation& animation, std::string_view name)
{
    if (name.empty())
    {
        return animation.clips.empty() ? nullptr : &animation.clips.front();
    }
    const auto found = std::ranges::find(animation.clips, name, &ecs::AnimationClip::name);
    return found == animation.clips.end() ? nullptr : &*found;
}

bool play(ecs::SpriteAnimation& animation, std::string_view clip)
{
    if (find_clip(animation, clip) == nullptr)
    {
        return false;
    }
    if (animation.clip != clip)
    {
        animation.clip = clip;
        animation.time = {};
    }
    animation.is_playing = true;
    return true;
}

bool advance(ecs::SpriteAnimation& animation, std::chrono::duration<float> delta)
{
    const ecs::AnimationClip* clip = find_clip(animation, animation.clip);
    contract_assert(clip != nullptr);
    const std::chrono::duration<float> length = clip_length(*clip);
    if (length <= std::chrono::duration<float>::zero())
    {
        animation.time = {};
        return false;
    }

    const std::chrono::duration<float> before = animation.time;
    animation.time += delta * std::max(animation.speed, 0.0f);
    if (clip->is_looping)
    {
        animation.time =
            std::chrono::duration<float>{std::fmod(animation.time.count(), length.count())};
        return false;
    }
    // A clip that does not loop stops on its last frame and reports its end only once, in
    // the frame that reaches it
    animation.time = std::min(animation.time, length);
    return before < length && animation.time >= length;
}

} // namespace ember::animation
