module ember.debug;

import ember.ecs;
import std;

namespace ember::debug
{

namespace
{

// Numbers closer to zero than this would be written as 0.00.
constexpr double smallest_fixed_number = 0.005;
// Numbers from this on are written with an exponent instead of many digits.
constexpr double largest_fixed_number = 1e7;

std::string format_number(double number)
{
    const double size = std::abs(number);
    if (size == 0.0)
    {
        // Without the sign of a negative zero
        return "0.00";
    }
    if (size < smallest_fixed_number)
    {
        return std::format("{:.2g}", number);
    }
    if (size >= largest_fixed_number)
    {
        return std::format("{:.2e}", number);
    }
    return std::format("{:.2f}", number);
}

const ecs::ComponentRegistry& registry_of(const ecs::World& world)
{
    if (const auto* registry = world.try_resource<ecs::ComponentRegistry>())
    {
        return *registry;
    }
    // Worlds made without an application, as in tests, have no registry; the engine
    // components are known anyway.
    static const ecs::ComponentRegistry engine_components{};
    return engine_components;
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
    for (const ecs::ComponentInfo& component : registry_of(world).components())
    {
        if (component.has(world, entity))
        {
            summary.components.push_back(
                {.name = component.name, .fields = component.fields(world, entity)});
        }
    }
    return summary;
}

std::string format_value(const ecs::ComponentField& field)
{
    return field.number ? format_number(*field.number) + field.unit : field.value;
}

} // namespace ember::debug
