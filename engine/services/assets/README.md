# assets

The files of a game: the asset catalog that holds them, embedded into the executable with
`#embed` or read from disk, the asset manager that decodes them into textures, sounds, music
and fonts, and scenes, which save and load entities as JSON.

[`examples/render_demo`](../../../examples/render_demo/main.cpp) uses all of it.

## Setup

`AssetsPlugin` inserts an empty `AssetCatalog` and an `AssetManager` into the world. Add it
after the platform plugin, whose graphics and audio the manager uses:

```cpp
app.add_plugin(ember::platform::PlatformPlugin{});
app.add_plugin(ember::assets::AssetsPlugin{});
```

## Files: the catalog

The catalog maps names to file contents. The extension of a name tells the manager the
format of the file, so names keep their extensions.

**Embedded files** are part of the executable, so a game ships as a single file and never
touches the disk. The catalog only refers to their bytes:

```cpp
constexpr unsigned char girl_png[] = {
#embed "assets/girl.png"
};

catalog.add("girl.png", std::as_bytes(std::span{girl_png}));
```

**Files on disk** are read at run time, which suits assets that are still being made, mods
or levels a player edits. The catalog keeps their contents:

```cpp
catalog.add_file("assets/girl.png");                     // registered as "girl.png"
catalog.add_file("drafts/level_v3.json", "level.json");  // under another name
catalog.add_directory("assets");  // assets/sprites/slime.png as "sprites/slime.png"
```

Relative paths start from the folder the game is started in. Both functions return
`AssetError::CannotReadFile` if something cannot be read. A file added under a name that is
taken replaces the old one, whichever way either was added, so a game can embed its files and
read newer versions from disk over them.

## Loading: the manager

The manager decodes a file the first time its name is loaded and returns the cached handle
after that:

```cpp
auto& manager = world.resource<ember::assets::AssetManager>();
std::expected<Handle<Texture>, AssetError> girl = manager.load_texture("girl.png");
```

| Function       | Formats                                       |
|----------------|-----------------------------------------------|
| `load_texture` | `.png`, `.bmp`, `.qoi`, `.gif`                |
| `load_sound`   | `.wav`, `.ogg`, `.mp3`, `.qoa`                |
| `load_music`   | `.wav`, `.ogg`, `.mp3`, `.qoa`, `.xm`, `.mod` |
| `load_font`    | `.ttf`, `.otf`, in a size given in pixels     |

Errors: `NotFound` (no such name in the catalog), `InvalidData` (a corrupt file or an
unsupported format), `GraphicsUnavailable` or `AudioUnavailable` (no window or no audio
device).

`unload(name)` and `clear()` free resources; their handles become stale, and loading the name
again decodes the file again, for example after a newer version was read from disk.
`name_of(handle)` returns the name a texture, sound or music was loaded from.

## Scenes

A scene is a JSON document with entities and their components:

```json
{
    "entities": [
        {
            "Name": {"value": "player"},
            "Transform": {"position": {"x": 64, "y": 32}},
            "Sprite": {"texture": "girl.png", "layer": 2}
        }
    ]
}
```

Each member of an entity is a component, named after its type, with a member for each field.
Members that are left out keep their default values, so a scene written by hand only needs the
values that differ. Enums are written by the names of their enumerators. Asset handles are
written as the names of the assets and loaded through the manager when the scene is loaded.

```cpp
// Creates the entities; on error nothing is created
auto entities = ember::assets::load_scene(world, *catalog.find_text("level.json"));
if (!entities)
{
    // For example path "entities.2.Transform.position", message "expected an object"
    log_error("{}: {}", entities.error().path, entities.error().message);
}

std::string all = ember::assets::save_scene(world);                // every entity
std::string some = ember::assets::save_scene(world, level_entities);  // chosen entities
```

`save_scene` returns the text; a game writes it wherever it likes, for example with
`std::ofstream`. Scenes contain the components registered in the world's
`ecs::ComponentRegistry`: the engine components are registered already, and a game registers
its own before it loads a scene that uses them:

```cpp
struct Coin
{
    int value = 1;
};

world.resource<ember::ecs::ComponentRegistry>().register_component<Coin>();
```

That is all a component type needs. It is saved and loaded with C++26 reflection, which
visits its fields at compile time, so no code is written per type. The fields may be numbers,
`bool`, `std::string`, enums, `std::chrono::duration`, `std::vector`, texture, sound and music
handles, and structs of these.

## Other JSON files

Settings and other data are read the same way with `ember::Json` and `ember::from_json` from
`common`:

```cpp
struct Settings
{
    float volume = 0.8f;
    bool is_fullscreen = false;
};

std::expected<Settings, ember::JsonError> settings =
    ember::Json::parse(*catalog.find_text("settings.json"))
        .and_then([](const ember::Json& json) { return ember::from_json<Settings>(json); });
```
