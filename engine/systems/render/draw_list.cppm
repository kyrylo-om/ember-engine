export module ember.render:draw_list;

import :shape_queue;
import ember.common;
import ember.ecs;
import ember.platform;
import std;

export namespace ember::render
{

/// Sprite ready to be drawn: its texture and where it goes.
struct SpriteDraw
{
    /// Texture to draw from.
    Handle<Texture> texture{};
    /// Part of the texture, position, rotation, scale and color.
    platform::TextureDraw draw{};
};

/// One entry of a `DrawList`.
struct DrawItem
{
    /// What to draw.
    std::variant<SpriteDraw, Shape> content{};
    /// Draw order; items with a higher layer are drawn on top.
    int layer = 0;
};

/// Returns how a sprite is drawn with a transform.
/// @param sprite Texture, part of the texture, color and mirroring.
/// @param transform Position, rotation and scale.
/// @return The sprite ready to be added to a `DrawList`.
SpriteDraw make_sprite_draw(const ecs::Sprite& sprite, const ecs::Transform& transform);

/// Returns a shape moved to another place.
/// @param shape The shape.
/// @param offset Distance to move it by, in world units.
/// @return The shape with every point of its geometry moved.
Shape moved(const Shape& shape, Vec2 offset);

/// Collects the sprites and shapes of a frame and draws them in layer order.
///
/// Within a layer sprites come before shapes, and both keep the order they were added in.
/// @note Keeps its memory when it is cleared, so a list reused every frame stops allocating.
class DrawList
{
public:
    /// Adds a sprite.
    /// @param sprite The sprite.
    /// @param layer Draw order of the sprite.
    void add(const SpriteDraw& sprite, int layer);

    /// Adds a shape; its draw order is `Shape::layer`.
    /// @param shape The shape.
    void add(const Shape& shape);

    /// Sorts the items into the order they are drawn in.
    void sort();

    /// Returns the items in the order they were added, or in draw order after `sort()`.
    std::span<const DrawItem> items() const;

    /// Draws the items in their current order.
    /// @param graphics Service that draws them; a view and a frame have to be started.
    void draw(platform::Graphics& graphics) const;

    /// Removes all items.
    void clear();

private:
    std::vector<DrawItem> m_items{};
};

} // namespace ember::render
