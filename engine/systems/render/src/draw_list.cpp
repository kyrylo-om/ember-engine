module ember.render;

import ember.platform;
import std;

namespace ember::render
{

namespace
{

// Calls the right drawing function for the kind of a shape.
struct ShapeDrawer
{
    platform::Graphics& graphics;
    Color color{};

    void operator()(const RectShape& shape) const
    {
        if (shape.outline > 0.0f)
        {
            graphics.draw_rect_outline(shape.rect, shape.outline, color);
        }
        else
        {
            graphics.draw_rect(shape.rect, color);
        }
    }

    void operator()(const CircleShape& shape) const
    {
        if (shape.is_outline)
        {
            graphics.draw_circle_outline(shape.center, shape.radius, color);
        }
        else
        {
            graphics.draw_circle(shape.center, shape.radius, color);
        }
    }

    void operator()(const LineShape& shape) const
    {
        graphics.draw_line(shape.from, shape.to, shape.thickness, color);
    }
};

// Calls the right drawing function for the kind of an item.
struct ItemDrawer
{
    platform::Graphics& graphics;

    void operator()(const SpriteDraw& sprite) const
    {
        graphics.draw_texture(sprite.texture, sprite.draw);
    }

    void operator()(const Shape& shape) const
    {
        std::visit(ShapeDrawer{graphics, shape.color}, shape.geometry);
    }
};

// Moves every point of the geometry of a shape.
struct ShapeMover
{
    Vec2 offset{};

    void operator()(RectShape& shape) const
    {
        shape.rect.position += offset;
    }

    void operator()(CircleShape& shape) const
    {
        shape.center += offset;
    }

    void operator()(LineShape& shape) const
    {
        shape.from += offset;
        shape.to += offset;
    }
};

} // namespace

SpriteDraw make_sprite_draw(const ecs::Sprite& sprite, const ecs::Transform& transform)
{
    return {sprite.texture,
            {.source = sprite.source,
             .position = transform.position,
             .scale = transform.scale,
             .rotation = transform.rotation,
             .tint = sprite.tint,
             .is_flipped_x = sprite.is_flipped_x,
             .is_flipped_y = sprite.is_flipped_y}};
}

Shape moved(const Shape& shape, Vec2 offset)
{
    Shape result = shape;
    std::visit(ShapeMover{offset}, result.geometry);
    return result;
}

void DrawList::add(const SpriteDraw& sprite, int layer)
{
    m_items.push_back({sprite, layer});
}

void DrawList::add(const Shape& shape)
{
    m_items.push_back({shape, shape.layer});
}

void DrawList::sort()
{
    // Sprites are first in the variant, so its index puts them before the shapes of a layer. The
    // stable sort keeps the order of the items that are still equal.
    std::ranges::stable_sort(m_items, {}, [](const DrawItem& item)
                             { return std::pair{item.layer, item.content.index()}; });
}

std::span<const DrawItem> DrawList::items() const
{
    return m_items;
}

void DrawList::draw(platform::Graphics& graphics) const
{
    for (const DrawItem& item : m_items)
    {
        std::visit(ItemDrawer{graphics}, item.content);
    }
}

void DrawList::clear()
{
    m_items.clear();
}

} // namespace ember::render
