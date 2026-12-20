module ember.render;

import ember.common;
import ember.ecs;

namespace ember::render
{

Vec2 parallax_offset(const ecs::Parallax& parallax, Vec2 camera_position)
{
    return (camera_position - parallax.origin) * (1.0f - parallax.depth);
}

} // namespace ember::render
