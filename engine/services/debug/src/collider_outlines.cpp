module ember.debug;

import ember.common;
import ember.ecs;
import ember.platform;
import std;

namespace ember::debug
{

namespace
{

// Thickness on the screen, so outlines stay thin however far the camera zooms in
constexpr float outline_pixels = 1.0f;
constexpr Color solid_color{.r = 0, .g = 255, .b = 96, .a = 255};
constexpr Color trigger_color{.r = 255, .g = 200, .b = 0, .a = 255};

// Turns a vector clockwise on the screen, where y points down.
Vec2 rotated(Vec2 vector, float angle)
{
    const float cosine = std::cos(angle);
    const float sine = std::sin(angle);
    return {vector.x * cosine - vector.y * sine, vector.x * sine + vector.y * cosine};
}

ecs::Camera first_camera(const ecs::World& world)
{
    for (const auto [entity, camera] : world.view<ecs::Camera>())
    {
        return camera;
    }
    return {};
}

} // namespace

Vec2 collider_center(const ecs::Transform& transform, const ecs::Collider& collider)
{
    return transform.position + rotated(collider.offset, transform.rotation);
}

std::array<Vec2, 4> box_corners(const ecs::Transform& transform, const ecs::Collider& collider)
{
    const Vec2 center = collider_center(transform, collider);
    const Vec2 half = collider.size / 2.0f;
    const std::array<Vec2, 4> unrotated{Vec2{-half.x, -half.y}, Vec2{half.x, -half.y},
                                        Vec2{half.x, half.y}, Vec2{-half.x, half.y}};
    std::array<Vec2, 4> corners{};
    std::ranges::transform(unrotated, corners.begin(), [&](Vec2 corner)
                           { return center + rotated(corner, transform.rotation); });
    return corners;
}

void draw_collider_outlines(const ecs::World& world, platform::Graphics& graphics)
{
    const ecs::Camera camera = first_camera(world);
    const Vec2 screen_size = world.resource<platform::Window>().size();
    graphics.begin_view({.target = camera.position,
                         .offset = screen_size / 2.0f,
                         .zoom = camera.zoom,
                         .rotation = camera.rotation});

    const float thickness = outline_pixels / camera.zoom;
    for (const auto [entity, transform, collider] : world.view<ecs::Transform, ecs::Collider>())
    {
        const Color color = collider.is_trigger ? trigger_color : solid_color;
        if (collider.shape == ecs::ColliderShape::Circle)
        {
            graphics.draw_circle_outline(collider_center(transform, collider), collider.radius,
                                         color);
            continue;
        }
        const std::array<Vec2, 4> corners = box_corners(transform, collider);
        for (std::size_t i = 0; i < corners.size(); ++i)
        {
            graphics.draw_line(corners[i], corners[(i + 1) % corners.size()], thickness, color);
        }
    }
    graphics.end_view();
}

} // namespace ember::debug
