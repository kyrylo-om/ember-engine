export module ember.ecs:registry;

import :entity;
import :world;
import ember.common;
import std;

namespace ember::ecs
{

// Writes a value as text: enums by the name of their enumerator, types that std::format knows
// with it, other ranges element by element, as in [1, 2], and other aggregates field by field,
// as in {x: 3, y: 4}.
template <typename V>
void append_value(std::string& text, const V& value)
{
    if constexpr (std::is_enum_v<V>)
    {
        if (const std::optional<std::string_view> name = enum_to_string(value))
        {
            text += *name;
        }
        else
        {
            std::format_to(std::back_inserter(text), "{}", std::to_underlying(value));
        }
    }
    else if constexpr (std::formattable<V, char>)
    {
        std::format_to(std::back_inserter(text), "{}", value);
    }
    else if constexpr (std::ranges::input_range<V>)
    {
        text += '[';
        bool is_first = true;
        for (const auto& element : value)
        {
            text += is_first ? "" : ", ";
            is_first = false;
            append_value(text, element);
        }
        text += ']';
    }
    else if constexpr (std::is_aggregate_v<V>)
    {
        text += '{';
        bool is_first = true;
        for_each_field(value,
                       [&](std::string_view name, const auto& field)
                       {
                           text += is_first ? "" : ", ";
                           is_first = false;
                           text += name;
                           text += ": ";
                           append_value(text, field);
                       });
        text += '}';
    }
    else
    {
        text += '?';
    }
}

template <typename V>
concept FloatingDuration = requires {
    typename V::rep;
    typename V::period;
} && std::floating_point<typename V::rep>;

} // namespace ember::ecs

export namespace ember::ecs
{

/// Name and value of one field of a component.
struct ComponentField
{
    /// Name of the field, for example "position".
    std::string_view name{};
    /// Value as text, for example "{x: 3, y: 4}". Enums are written by the name of their
    /// enumerator.
    std::string value{};
    /// The value if it is a floating-point number or a duration counted with one, for tools
    /// that choose the number of decimals themselves.
    std::optional<double> number{};
    /// Unit of `number` if it is a duration, for example "s"; empty for plain numbers.
    std::string unit{};
    /// The fields of the value if it is an aggregate, for example "x" and "y" of a position.
    std::vector<ComponentField> parts{};
};

/// Description of a registered component type, for tools that handle components by name:
/// scene loading and saving, and the debug inspector.
struct ComponentInfo
{
    /// Name of the component type without namespaces, for example "Transform".
    std::string_view name{};
    /// Returns true if the entity is alive and has a component of this type.
    bool (*has)(const World& world, Entity entity) = nullptr;
    /// Returns every field of the entity's component of this type, in declaration order;
    /// empty if the entity has no such component.
    std::vector<ComponentField> (*fields)(const World& world, Entity entity) = nullptr;
    /// Converts the entity's component of this type to JSON, as `ember::to_json` does; null if
    /// the entity has no such component. Handles are written by the names `names` gives them.
    Json (*to_json)(const World& world, Entity entity, const AssetNames* names) = nullptr;
    /// Reads a component of this type from JSON, as `ember::from_json` does, and adds it to
    /// the entity, replacing the component it already has. Handles are loaded through `names`.
    /// On error the entity is left unchanged.
    std::expected<void, JsonError> (*from_json)(World& world, Entity entity, const Json& json,
                                                AssetNames* names) = nullptr;
};

/// Stores a `ComponentInfo` for every registered component type. Stored as a world resource.
class ComponentRegistry
{
public:
    /// Creates a registry with the engine components registered: `Name`, `Transform`,
    /// `Velocity`, `RigidBody`, `Collider`, `Sprite`, `SpriteAnimation`, `Camera` and
    /// `Emitter`.
    ComponentRegistry();

    /// Registers a component type. Registering a type again does nothing.
    /// @tparam T Type of the component; an aggregate, as all components are, whose fields
    /// `ember::to_json` supports.
    /// @note Types are told apart by their name without namespaces, so two component types
    /// must not have the same name.
    template <typename T>
        requires std::is_aggregate_v<T>
    void register_component();

    /// Returns the component type with the given name.
    /// @param name Name of the type without namespaces, for example "Transform".
    /// @return The description, or nullptr if no type with this name is registered.
    const ComponentInfo* find(std::string_view name) const;

    /// Returns all registered component types in registration order.
    std::span<const ComponentInfo> components() const;

private:
    std::vector<ComponentInfo> m_components{};
};

} // namespace ember::ecs

namespace ember::ecs
{

template <typename V>
ComponentField make_field(std::string_view name, const V& value)
{
    ComponentField field{.name = name};
    append_value(field.value, value);
    if constexpr (std::floating_point<V>)
    {
        field.number = static_cast<double>(value);
    }
    else if constexpr (FloatingDuration<V>)
    {
        field.number = static_cast<double>(value.count());
        field.unit = std::format("{:%q}", value);
    }
    else if constexpr (std::is_aggregate_v<V> && !std::formattable<V, char>)
    {
        for_each_field(value, [&field](std::string_view part_name, const auto& part)
                       { field.parts.push_back(make_field(part_name, part)); });
    }
    return field;
}

} // namespace ember::ecs

export namespace ember::ecs
{

template <typename T>
    requires std::is_aggregate_v<T>
void ComponentRegistry::register_component()
{
    constexpr std::string_view name = type_name<T>();
    if (find(name) != nullptr)
    {
        return;
    }
    m_components.push_back({
        .name = name,
        .has = [](const World& world, Entity entity)
        { return world.is_alive(entity) && world.has<T>(entity); },
        .fields =
            [](const World& world, Entity entity)
        {
            std::vector<ComponentField> fields{};
            if (const T* component = world.try_get<T>(entity))
            {
                for_each_field(*component, [&](std::string_view field_name, const auto& value)
                               { fields.push_back(make_field(field_name, value)); });
            }
            return fields;
        },
        .to_json =
            [](const World& world, Entity entity, const AssetNames* names)
        {
            const T* component = world.try_get<T>(entity);
            return component == nullptr ? Json{} : ember::to_json(*component, names);
        },
        .from_json = [](World& world, Entity entity, const Json& json,
                        AssetNames* names) -> std::expected<void, JsonError>
        {
            std::expected<T, JsonError> component = ember::from_json<T>(json, names);
            if (!component)
            {
                return std::unexpected{std::move(component.error())};
            }
            world.add<T>(entity, std::move(*component));
            return {};
        },
    });
}

} // namespace ember::ecs
