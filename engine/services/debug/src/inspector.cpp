module ember.debug;

import ember.ecs;
import std;

namespace ember::debug
{

namespace
{

template <typename T>
void add_if_present(const ecs::World& world, std::string_view component_name,
                    EntitySummary& summary)
{
    if (world.has<T>(summary.entity))
    {
        summary.components.push_back(component_name);
    }
}

} // namespace

std::vector<ecs::Entity> named_entities(const ecs::World& world)
{
    std::vector<std::pair<std::string_view, ecs::Entity>> named{};
    for (const auto [entity, name] : world.view<ecs::Name>())
    {
        named.emplace_back(name.value, entity);
    }
    std::ranges::sort(named);

    std::vector<ecs::Entity> entities{};
    entities.reserve(named.size());
    for (const auto& [name, entity] : named)
    {
        entities.push_back(entity);
    }
    return entities;
}

std::vector<ecs::Entity> find_entities(const ecs::World& world, std::string_view name)
{
    std::vector<ecs::Entity> entities{};
    for (const auto [entity, entity_name] : world.view<ecs::Name>())
    {
        if (entity_name.value == name)
        {
            entities.push_back(entity);
        }
    }
    return entities;
}

std::optional<EntitySummary> inspect(const ecs::World& world, ecs::Entity entity)
{
    if (!world.is_alive(entity))
    {
        return std::nullopt;
    }
    EntitySummary summary{.entity = entity};
    if (const auto* name = world.try_get<ecs::Name>(entity))
    {
        summary.name = name->value;
    }
    add_if_present<ecs::Name>(world, "Name", summary);
    add_if_present<ecs::Transform>(world, "Transform", summary);
    add_if_present<ecs::Velocity>(world, "Velocity", summary);
    add_if_present<ecs::RigidBody>(world, "RigidBody", summary);
    add_if_present<ecs::Collider>(world, "Collider", summary);
    add_if_present<ecs::Sprite>(world, "Sprite", summary);
    add_if_present<ecs::Camera>(world, "Camera", summary);
    add_if_present<ecs::Emitter>(world, "Emitter", summary);
    return summary;
}

} // namespace ember::debug
