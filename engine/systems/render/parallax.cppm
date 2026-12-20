export module ember.render:parallax;

import ember.common;
import ember.ecs;

export namespace ember::render
{

/// Returns how far something with a parallax is drawn from its place in the world.
/// @param parallax Depth and origin of the parallax.
/// @param camera_position Point of the world in the center of the screen.
/// @return Shift in world units; zero for depth 1.
Vec2 parallax_offset(const ecs::Parallax& parallax, Vec2 camera_position);

} // namespace ember::render
