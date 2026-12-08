module ember.render;

import ember.ecs;
import ember.platform;

namespace ember::render
{

platform::View make_view(const ecs::Camera& camera, Vec2 screen_size)
{
    return {.target = camera.position,
            .offset = screen_size / 2.0f,
            .zoom = camera.zoom,
            .rotation = camera.rotation};
}

} // namespace ember::render
