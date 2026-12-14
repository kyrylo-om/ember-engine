// Outlines of colliders, drawn by the overlay to show the shapes physics works with. They follow
// the rules of ecs::Collider: the shape and its offset turn with Transform::rotation, and
// Transform::scale does not change them.
export module ember.debug:collider_outlines;

import ember.common;
import ember.ecs;
import ember.platform;
import std;

export namespace ember::debug
{

/// Returns the point of the world where the center of a collider's shape is.
/// @param transform Transform of the entity with the collider.
/// @param collider The collider.
/// @return The position of the entity moved by the offset of the collider, which turns with
/// the rotation of the entity.
Vec2 collider_center(const ecs::Transform& transform, const ecs::Collider& collider);

/// Returns the corners of a box collider in world coordinates.
/// @param transform Transform of the entity with the collider.
/// @param collider The collider; its `size` is used, whatever its shape.
/// @return The corners that are top-left, top-right, bottom-right and bottom-left before the
/// box is turned.
std::array<Vec2, 4> box_corners(const ecs::Transform& transform, const ecs::Collider& collider);

/// Draws the outline of every collider in the world, solid ones and triggers in different
/// colors.
/// @param world World with the colliders, the cameras and a `platform::Window` resource.
/// @param graphics Graphics to draw with, between the start and the end of a frame.
/// @note The world is seen through the first entity with an `ecs::Camera`, or through a
/// default camera if there is none. In a world with several cameras this can be another
/// camera than the one the world is drawn with.
void draw_collider_outlines(const ecs::World& world, platform::Graphics& graphics);

} // namespace ember::debug
