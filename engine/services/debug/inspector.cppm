// What the entity inspector knows about entities. The world cannot list all its entities, so
// the inspector shows those with an ecs::Name. It cannot list the component types of an entity
// either, so it asks every type in the world's ecs::ComponentRegistry whether the entity has
// it; the registry reads the fields with reflection.
export module ember.debug:inspector;

import ember.common;
import ember.ecs;
import std;

export namespace ember::debug
{

/// A component of an entity with the values of its fields.
struct ComponentSummary
{
    /// Name of the component type, such as "Transform".
    std::string_view name{};
    /// Every field of the component in declaration order, with its value as text.
    std::vector<ecs::ComponentField> fields{};
};

/// What the inspector shows about one entity.
struct EntitySummary
{
    /// The entity.
    ecs::Entity entity{};
    /// Value of its `ecs::Name`; empty if it has none.
    std::string name{};
    /// The registered components it has, in registration order. Components whose type is not
    /// registered in the `ecs::ComponentRegistry` are not listed.
    std::vector<ComponentSummary> components{};
};

/// A change of one field of a component, made by the user in the inspector.
struct FieldEdit
{
    /// Entity with the component.
    ecs::Entity entity{};
    /// Name of the component type, such as "Transform".
    std::string component{};
    /// Name of the field, with a dot before each part, such as "position.x".
    std::string path{};
    /// The new value, as `ember::to_json` writes it.
    Json value{};
};

/// Returns all entities that have an `ecs::Name`, which are the entities the inspector lists.
/// @param world World with the entities.
/// @return The entities, sorted by name.
std::vector<ecs::Entity> named_entities(const ecs::World& world);

/// Returns all entities whose `ecs::Name` equals a name.
/// @param world World with the entities.
/// @param name Name to look for.
/// @return The entities with this name; empty if there are none.
std::vector<ecs::Entity> find_entities(const ecs::World& world, std::string_view name);

/// Describes an entity for the inspector: its name and its components with their fields.
/// @param world World with the entity. Its `ecs::ComponentRegistry` resource tells which
/// component types are listed; a world without one lists the engine components.
/// @param entity Entity to describe.
/// @return The summary, or `std::nullopt` if the entity is not alive.
[[nodiscard]] std::optional<EntitySummary> inspect(const ecs::World& world, ecs::Entity entity);

/// Sets the field of a component to the value the user chose.
/// @param world World with the entity.
/// @param edit The change to make.
/// @return Nothing, or why the component was left unchanged. A mass or a collider size that is
/// not positive is refused, because the physics cannot simulate such a body.
[[nodiscard]] std::expected<void, std::string> apply_edit(ecs::World& world, const FieldEdit& edit);

/// Writes the value of a field for reading while it changes. Numbers get a fixed number of
/// decimals, so that their length stays the same; tiny numbers get more, so that they do not
/// look like zero. Other values are written as they are.
/// @param field Field to write.
/// @return The text, for example "480.00" or "1.50s".
std::string format_value(const ecs::ComponentField& field);

} // namespace ember::debug
