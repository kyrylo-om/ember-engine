module ember.debug;

import ember.common;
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

// Returns what keeps the physics from simulating the entity, or nothing.
std::string_view body_problem(const ecs::World& world, ecs::Entity entity)
{
    const auto* body = world.try_get<ecs::RigidBody>(entity);
    if (body != nullptr && body->type == ecs::BodyType::Dynamic && !(body->mass > 0.0f))
    {
        return "the mass of a dynamic body must be greater than zero";
    }
    if (const auto* collider = world.try_get<ecs::Collider>(entity))
    {
        const bool is_box = collider->shape == ecs::ColliderShape::Box;
        if (is_box && !(collider->size.x > 0.0f && collider->size.y > 0.0f))
        {
            return "the size of a box collider must be greater than zero";
        }
        if (!is_box && !(collider->radius > 0.0f))
        {
            return "the radius of a circle collider must be greater than zero";
        }
    }
    return "";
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

std::expected<void, std::string> apply_edit(ecs::World& world, const FieldEdit& edit)
{
    const ecs::ComponentInfo* component = registry_of(world).find(edit.component);
    if (component == nullptr || !component->has(world, edit.entity))
    {
        return std::unexpected{std::format("the entity has no {}", edit.component)};
    }

    const auto* body = world.try_get<ecs::RigidBody>(edit.entity);
    const auto* collider = world.try_get<ecs::Collider>(edit.entity);
    const std::optional old_body = body != nullptr ? std::optional{*body} : std::nullopt;
    const std::optional old_collider =
        collider != nullptr ? std::optional{*collider} : std::nullopt;
    if (const auto result = component->set_field(world, edit.entity, edit.path, edit.value);
        !result)
    {
        return std::unexpected{
            std::format("{}.{}: {}", edit.component, edit.path, result.error().message)};
    }

    const std::string_view problem = body_problem(world, edit.entity);
    if (problem.empty())
    {
        return {};
    }
    if (old_body)
    {
        world.get<ecs::RigidBody>(edit.entity) = *old_body;
    }
    if (old_collider)
    {
        world.get<ecs::Collider>(edit.entity) = *old_collider;
    }
    return std::unexpected{std::string{problem}};
}

std::string format_value(const ecs::ComponentField& field)
{
    return field.number ? format_number(*field.number) + field.unit : field.value;
}

} // namespace ember::debug
