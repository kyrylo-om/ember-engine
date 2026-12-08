module ember.render;

import ember.ecs;
import ember.platform;

namespace ember::render
{

ecs::Camera active_camera(const ecs::World& world)
{
    if (const auto* active = world.try_resource<ActiveCamera>())
    {
        if (const auto* camera = world.try_get<ecs::Camera>(active->entity))
        {
            return *camera;
        }
    }
    for (const auto [entity, camera] : world.view<ecs::Camera>())
    {
        return camera;
    }
    return {};
}

platform::View active_view(const ecs::World& world)
{
    return make_view(active_camera(world), world.resource<platform::Window>().size());
}

} // namespace ember::render
