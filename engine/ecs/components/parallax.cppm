export module ember.ecs:parallax;

import ember.common;

export namespace ember::ecs
{

/// Makes something move over the screen slower or faster than the world, so that it looks far
/// behind it or close in front of it.
///
/// It is drawn at its place in the world, shifted by `(camera position - origin) * (1 - depth)`.
/// Only the picture moves: the `Transform`, physics and particles do not change.
struct Parallax
{
    /// Speed over the screen relative to the world: 0 stays still on the screen like the sky,
    /// values between 0 and 1 are behind the world, 1 is in the world, and larger values are
    /// in front of it.
    float depth = 1.0f;
    /// Position of the camera at which nothing is shifted. Parts of one layer use the same
    /// origin, which keeps the distances between them. With its own position as the origin,
    /// an object is in the center of the screen when the camera reaches that position.
    Vec2 origin{};
};

} // namespace ember::ecs
