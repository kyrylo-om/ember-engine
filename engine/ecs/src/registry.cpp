module ember.ecs;

import std;

namespace ember::ecs
{

ComponentRegistry::ComponentRegistry()
{
    register_component<Name>();
    register_component<Transform>();
    register_component<Velocity>();
    register_component<RigidBody>();
    register_component<Collider>();
    register_component<Sprite>();
    register_component<SpriteAnimation>();
    register_component<Parallax>();
    register_component<Camera>();
    register_component<Emitter>();
}

const ComponentInfo* ComponentRegistry::find(std::string_view name) const
{
    const auto found = std::ranges::find(m_components, name, &ComponentInfo::name);
    return found == m_components.end() ? nullptr : &*found;
}

std::span<const ComponentInfo> ComponentRegistry::components() const
{
    return m_components;
}

} // namespace ember::ecs
