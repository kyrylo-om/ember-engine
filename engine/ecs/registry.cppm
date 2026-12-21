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

// Values that point to something else. A number typed by hand would point nowhere.
template <typename V>
struct IsReference : std::is_same<V, Entity>
{
};

template <typename Tag>
struct IsReference<Handle<Tag>> : std::true_type
{
};

template <typename E>
constexpr auto make_enumerator_names()
{
    constexpr std::size_t count = std::meta::enumerators_of(^^E).size();
    std::array<std::string_view, count> names{};
    std::size_t index = 0;
    template for (constexpr std::meta::info enumerator :
                  std::define_static_array(std::meta::enumerators_of(^^E)))
    {
        names[index++] = std::meta::identifier_of(enumerator);
    }
    return names;
}

template <typename E>
constexpr auto enumerator_names = make_enumerator_names<E>();

} // namespace ember::ecs

export namespace ember::ecs
{

/// How a tool can let the user edit the value of a field.
enum class FieldKind
{
    /// The value can only be shown: a list, a handle, an entity or an aggregate, whose parts
    /// can be edited one by one.
    ReadOnly,
    /// A floating-point number or a duration counted with one; see `ComponentField::number`.
    Number,
    /// An integer from `ComponentField::minimum` to `ComponentField::maximum`.
    Integer,
    /// True or false.
    Boolean,
    /// One of `ComponentField::choices`.
    Choice,
    /// Any text.
    Text,
    /// A `Color`, whose parts are its channels.
    Color,
};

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
    /// How the value can be edited.
    FieldKind kind = FieldKind::ReadOnly;
    /// Smallest value of an integer.
    std::int64_t minimum = 0;
    /// Largest value of an integer.
    std::int64_t maximum = 0;
    /// Names of the enumerators of an enum.
    std::span<const std::string_view> choices{};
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
    /// Sets one field of the entity's component of this type and leaves the others as they are.
    /// The path names the field, with a dot before each part, for example "position.x"; the
    /// value is written as `ember::to_json` writes it. Lists are set as a whole; handles and
    /// entities cannot be set. On error the component is left unchanged.
    std::expected<void, JsonError> (*set_field)(World& world, Entity entity, std::string_view path,
                                                const Json& value) = nullptr;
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
        field.kind = FieldKind::Number;
        field.number = static_cast<double>(value);
    }
    else if constexpr (FloatingDuration<V>)
    {
        field.kind = FieldKind::Number;
        field.number = static_cast<double>(value.count());
        field.unit = std::format("{:%q}", value);
    }
    else if constexpr (std::is_same_v<V, bool>)
    {
        field.kind = FieldKind::Boolean;
    }
    else if constexpr (std::is_integral_v<V> && !std::is_same_v<V, char>)
    {
        // JSON numbers hold larger integers only approximately
        constexpr std::int64_t largest = std::int64_t{1} << std::numeric_limits<double>::digits;
        field.kind = FieldKind::Integer;
        field.minimum = std::cmp_less(std::numeric_limits<V>::min(), -largest)
                            ? -largest
                            : static_cast<std::int64_t>(std::numeric_limits<V>::min());
        field.maximum = std::cmp_greater(std::numeric_limits<V>::max(), largest)
                            ? largest
                            : static_cast<std::int64_t>(std::numeric_limits<V>::max());
    }
    else if constexpr (std::is_enum_v<V>)
    {
        field.kind = FieldKind::Choice;
        field.choices = enumerator_names<V>;
    }
    else if constexpr (std::is_same_v<V, std::string>)
    {
        field.kind = FieldKind::Text;
    }
    else if constexpr (std::is_aggregate_v<V> && !std::formattable<V, char>)
    {
        for_each_field(value, [&field](std::string_view part_name, const auto& part)
                       { field.parts.push_back(make_field(part_name, part)); });
        if constexpr (std::is_same_v<V, Color>)
        {
            field.kind = FieldKind::Color;
        }
        else if constexpr (IsReference<V>::value)
        {
            for (ComponentField& part : field.parts)
            {
                part.kind = FieldKind::ReadOnly;
            }
        }
    }
    return field;
}

// Sets the value that a path leads to, or the value itself if the path is empty.
template <typename V>
std::expected<void, JsonError> set_value(V& value, std::string_view path, const Json& json)
{
    if constexpr (IsReference<V>::value)
    {
        return std::unexpected{JsonError{.message = "handles and entities cannot be set"}};
    }
    else
    {
        if (path.empty())
        {
            std::expected<V, JsonError> read = ember::from_json<V>(json);
            if (!read)
            {
                return std::unexpected{std::move(read.error())};
            }
            value = std::move(*read);
            return {};
        }
        const std::size_t dot = path.find('.');
        const std::string_view name = path.substr(0, dot);
        const std::string_view rest =
            dot == std::string_view::npos ? std::string_view{} : path.substr(dot + 1);
        std::expected<void, JsonError> result = std::unexpected{
            JsonError{.message = std::format("{} has no member \"{}\"", type_name<V>(), name)}};
        if constexpr (std::is_aggregate_v<V>)
        {
            for_each_field(value,
                           [&](std::string_view field_name, auto& field)
                           {
                               if (field_name == name)
                               {
                                   result = set_value(field, rest, json);
                               }
                           });
        }
        return result;
    }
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
        .set_field = [](World& world, Entity entity, std::string_view path,
                        const Json& value) -> std::expected<void, JsonError>
        {
            T* component = world.try_get<T>(entity);
            if (component == nullptr)
            {
                return std::unexpected{
                    JsonError{.message = std::format("the entity has no {}", type_name<T>())}};
            }
            std::expected<void, JsonError> result = set_value(*component, path, value);
            if (!result)
            {
                result.error().path = path;
            }
            return result;
        },
    });
}

} // namespace ember::ecs
