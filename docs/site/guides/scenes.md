# Scenes

A scene is a JSON file with entities and their components. Games use scenes for levels written
by hand or by tools, and for saving and loading the game.

## The format

```json
{
    "entities": [
        {
            "Name": {"value": "player"},
            "Transform": {"position": {"x": 64, "y": 32}},
            "Sprite": {"texture": "girl.png", "layer": 2}
        },
        {
            "Transform": {"position": {"x": 0, "y": 300}},
            "RigidBody": {"type": "Static"},
            "Collider": {"shape": "Box", "size": {"x": 800, "y": 40}}
        }
    ]
}
```

- Each member of an entity is a component, named after its type without the namespace.
- Each member of a component is a field. Fields that are left out keep their default values,
  so a scene written by hand only needs the values that differ.
- Enums are written by the names of their enumerators, such as `"Static"`.
- Asset handles are written as the names of the assets in the catalog, such as `"girl.png"`.
  They are loaded through the asset manager when the scene is loaded.
- Durations are written as their count, which is seconds for the engine components, such as
  `Emitter::lifetime`.

## Loading

```cpp
const auto text = world.resource<AssetCatalog>().find_text("level.json");
auto entities = ember::assets::load_scene(world, *text);
if (!entities)
{
    // For example path "entities.2.Transform.position", message "expected an object"
    ember::core::log_error("{}: {}", entities.error().path, entities.error().message);
}
```

`load_scene` returns the created entities, in the order of the file. Loading is all or
nothing: if any part of the file is wrong, no entity is created, and the error names the path
of the wrong value. Unknown components and unknown fields are errors too, so typos are found.

## Saving

```cpp
std::string all = ember::assets::save_scene(world);                // every entity
std::string some = ember::assets::save_scene(world, level_entities);  // chosen entities

std::ofstream{"save.json"} << some;
```

`save_scene` returns the text, and the game writes it wherever it likes. Saving chosen entities
lets a game save its level without the effects and other objects it creates while running. The
[render demo](../examples/render-demo.md) saves its scene with F5 and loads it with F9.

## The game's own components

Scenes contain the components registered in the world's `ecs::ComponentRegistry`. The engine
components are registered from the start; a game registers its own before it loads a scene that
uses them:

```cpp
struct Coin
{
    int value = 1;
    bool is_spinning = true;
};

world.resource<ember::ecs::ComponentRegistry>().register_component<Coin>();
```

```json
{"entities": [{"Transform": {"position": {"x": 40, "y": 0}}, "Coin": {"value": 5}}]}
```

That is all a component type needs. It is saved and loaded with C++26 static reflection, which
visits its fields at compile time, so no code is written per type. The fields may be numbers,
`bool`, `std::string`, enums, `std::chrono::duration`, `std::vector`, texture, sound and music
handles, and structs of these.

:::{note}
Components are told apart by their name without namespaces, so two component types of a game
must not have the same name.
:::

:::{seealso}
Every type and function used here is described on the API pages {doc}`ember.assets </api/assets>` and {doc}`ember.ecs </api/ecs>`.
:::
