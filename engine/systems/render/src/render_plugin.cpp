module ember.render;

import ember.common;
import ember.core;
import ember.ecs;
import ember.platform;
import std;

namespace ember::render
{

namespace
{

void collect_sprites(ecs::World& world, const platform::Graphics& graphics, Rect area,
                     Vec2 camera_position, bool is_culling_enabled, DrawList& list)
{
    for (const auto [entity, transform, sprite] : world.view<ecs::Transform, ecs::Sprite>())
    {
        const std::optional<Vec2> texture_size = graphics.texture_size(sprite.texture);
        if (!texture_size)
        {
            continue;
        }
        const Vec2 image_size = sprite.source.size == Vec2{} ? *texture_size : sprite.source.size;
        ecs::Transform drawn = transform;
        if (const auto* parallax = world.try_get<ecs::Parallax>(entity))
        {
            drawn.position += parallax_offset(*parallax, camera_position);
        }
        if (!is_culling_enabled || overlaps(sprite_bounds(drawn, image_size), area))
        {
            list.add(make_sprite_draw(sprite, drawn), sprite.layer);
        }
    }
}

} // namespace

void RenderPlugin::build(core::Application& app) const
{
    ecs::World& world = app.world();
    world.insert_resource(settings);
    world.insert_resource(ActiveCamera{});
    world.insert_resource(ShapeQueue{});

    app.add_system(core::Stage::Render, "render.draw_world",
                   // The list is kept between frames only to reuse its memory.
                   [list = DrawList{}](ecs::World& systems_world) mutable
                   {
                       auto& graphics = systems_world.resource<platform::Graphics>();
                       auto& shapes = systems_world.resource<ShapeQueue>();
                       const platform::View view = active_view(systems_world);
                       const Vec2 screen_size = systems_world.resource<platform::Window>().size();

                       list.clear();
                       collect_sprites(
                           systems_world, graphics, visible_area(view, screen_size), view.target,
                           systems_world.resource<RenderSettings>().is_culling_enabled, list);
                       for (const Shape& shape : shapes.shapes())
                       {
                           list.add(moved(shape, parallax_offset(shape.parallax, view.target)));
                       }
                       list.sort();

                       graphics.begin_view(view);
                       list.draw(graphics);
                       graphics.end_view();
                       shapes.clear();
                   });
}

} // namespace ember::render
