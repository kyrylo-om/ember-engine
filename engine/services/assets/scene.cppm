// Scenes: the entities of a world with their components, saved as a JSON document. Components
// are found by name in the world's ecs::ComponentRegistry and converted with reflection, so a
// component type only has to be registered to be saved and loaded.
export module ember.assets:scene;

import ember.common;
import ember.ecs;
import std;

export namespace ember::assets
{

/// Converts the entities of a world to a scene document.
///
/// The document is a JSON object with an array "entities". Every entity is an object with a
/// member for each of its components, named after the component type:
///
/// ```
/// {
///     "entities": [
///         {
///             "Name": {"value": "player"},
///             "Transform": {"position": {"x": 64, "y": 32}, "rotation": 0, ...}
///         }
///     ]
/// }
/// ```
/// Only components registered in the world's `ecs::ComponentRegistry` are saved, and entities
/// without such components are left out. Without a registry, the engine components are saved.
/// Asset handles are written as the names they were loaded from through the world's
/// `AssetManager`, or as null if there is none or it does not know the handle.
/// @param world World with the entities.
/// @return The document, ending with a line break.
[[nodiscard]] std::string save_scene(const ecs::World& world);

/// Converts some entities of a world to a scene document, for example the level without the
/// effects a game creates while it runs.
///
/// Writes the same document as `save_scene(world)`, with only the given entities.
/// @param world World with the entities.
/// @param entities Entities to save, in the order they are written. Entities that are not
/// alive or have no registered components are left out.
/// @return The document, ending with a line break.
[[nodiscard]] std::string save_scene(const ecs::World& world,
                                     std::span<const ecs::Entity> entities);

/// Creates the entities of a scene document in a world.
///
/// Reads documents written by `save_scene`. Members missing in a component keep their default
/// values, so a scene written by hand only needs the values that differ. Asset handles are
/// loaded by name through the world's `AssetManager`. A scene embedded like the other assets
/// is read with `load_scene(world, *catalog.find_text("level.json"))`.
/// @param world World to create the entities in.
/// @param text The scene document.
/// @return The created entities in the order of the document, or the path and reason of the
/// first error, for example path "entities.2.Transform.position" with message "expected an
/// object". On error no entity is created, but assets loaded on the way stay loaded.
/// @note Adds entities and components directly, so it must not be called while a view of the
/// world is being iterated.
[[nodiscard]] std::expected<std::vector<ecs::Entity>, JsonError> load_scene(ecs::World& world,
                                                                            std::string_view text);

} // namespace ember::assets
