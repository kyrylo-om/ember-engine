module ember.render;

import ember.platform;
import std;

namespace ember::render
{

Rect visible_area(const platform::View& view, Vec2 screen_size)
{
    const std::array corners{
        platform::screen_to_world(view, {0.0f, 0.0f}),
        platform::screen_to_world(view, {screen_size.x, 0.0f}),
        platform::screen_to_world(view, {0.0f, screen_size.y}),
        platform::screen_to_world(view, screen_size),
    };
    Vec2 lowest = corners.front();
    Vec2 highest = corners.front();
    for (const Vec2 corner : corners)
    {
        lowest = {std::min(lowest.x, corner.x), std::min(lowest.y, corner.y)};
        highest = {std::max(highest.x, corner.x), std::max(highest.y, corner.y)};
    }
    return {lowest, highest - lowest};
}

Rect sprite_bounds(const ecs::Transform& transform, Vec2 image_size)
{
    const float half_width = std::abs(image_size.x * transform.scale.x) / 2.0f;
    const float half_height = std::abs(image_size.y * transform.scale.y) / 2.0f;
    const float sine = std::abs(std::sin(transform.rotation));
    const float cosine = std::abs(std::cos(transform.rotation));
    const Vec2 extent{half_width * cosine + half_height * sine,
                      half_width * sine + half_height * cosine};
    return {transform.position - extent, extent * 2.0f};
}

bool overlaps(Rect first, Rect second)
{
    return first.position.x <= second.position.x + second.size.x &&
           second.position.x <= first.position.x + first.size.x &&
           first.position.y <= second.position.y + second.size.y &&
           second.position.y <= first.position.y + first.size.y;
}

} // namespace ember::render
