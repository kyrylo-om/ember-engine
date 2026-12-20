# Assets

The assets module holds the files of a game and turns them into textures, sounds, music and
fonts. Files are either embedded into the executable with `#embed`, so the game ships as a
single file, or read from disk at run time.

```mermaid
flowchart LR
    files[("<b>Files</b><br>embedded or on disk")]
    catalog["<b>AssetCatalog</b><br>name → bytes"]
    manager["<b>AssetManager</b><br>decodes once, caches by name"]
    handles(["Handle#60;Texture#62;, Handle#60;Sound#62;, …"]):::accent
    files --> catalog --> manager --> handles
    classDef accent stroke-width:2px
```

## Setup

`assets::AssetsPlugin` inserts an empty `assets::AssetCatalog` and an `assets::AssetManager`.
Add it after the platform plugin, whose graphics and audio the manager uses:

```cpp
app.add_plugin(ember::platform::PlatformPlugin{});
app.add_plugin(ember::assets::AssetsPlugin{});
```

## Files: the catalog

The catalog maps names to file contents. The extension of a name tells the manager the format
of the file, so names keep their extensions.

### Embedded files

Embedded files are part of the executable, so the game never touches the disk. The catalog only
refers to their bytes:

```cpp
constexpr unsigned char girl_png[] = {
#embed "assets/girl.png"
};

catalog.add("girl.png", std::as_bytes(std::span{girl_png}));
```

### Files on disk

Files read at run time suit assets that are still being made, mods or levels a player edits.
The catalog keeps their contents:

```cpp
catalog.add_file("assets/girl.png");                     // registered as "girl.png"
catalog.add_file("drafts/level_v3.json", "level.json");  // under another name
catalog.add_directory("assets");  // assets/sprites/slime.png as "sprites/slime.png"
```

Relative paths start from the folder the game is started in. Both functions return
`AssetError::CannotReadFile` if something cannot be read.

A file added under a name that is taken replaces the old one, whichever way either was added.
So a game can embed its files and read newer versions from disk over them, which is how the
[render demo](../examples/render-demo.md) reloads its files while it runs.

Text files, such as scenes and settings, are read with `find_text()`:

```cpp
const std::optional<std::string_view> text = catalog.find_text("level.json");
```

## Loading: the manager

The manager decodes a file the first time its name is loaded and returns the cached handle
after that:

```cpp
auto& manager = world.resource<ember::assets::AssetManager>();
std::expected<Handle<Texture>, AssetError> girl = manager.load_texture("girl.png");
if (!girl)
{
    ember::core::log_error("girl.png cannot be loaded");
}
```

| Function       | Formats                                       |
|----------------|-----------------------------------------------|
| `load_texture` | `.png`, `.bmp`, `.qoi`, `.gif`                |
| `load_sound`   | `.wav`, `.ogg`, `.mp3`, `.qoa`                |
| `load_music`   | `.wav`, `.ogg`, `.mp3`, `.qoa`, `.xm`, `.mod` |
| `load_font`    | `.ttf`, `.otf`, in a size given in pixels     |

| `assets::AssetError`  | Reason                                                   |
|-----------------------|----------------------------------------------------------|
| `NotFound`            | no file with this name in the catalog                    |
| `InvalidData`         | the file is corrupt or its format is not supported       |
| `GraphicsUnavailable` | there is no window, so textures and fonts cannot load    |
| `AudioUnavailable`    | there is no audio device, so sounds and music cannot load |
| `CannotReadFile`      | a file on disk cannot be read                            |

### Handles

A `Handle<T>` is a small typed ID, not a pointer. Many handles can refer to the same resource,
and copying them is free. A handle does not own its resource: after the resource is freed, its
handles become stale, and drawing or playing a stale handle does nothing.

`unload(name)` and `clear()` free resources. Loading the name again decodes the file again, for
example after a newer version was read from disk. `name_of(handle)` returns the name a texture,
sound or music was loaded from, which is how [scenes](scenes.md) save handles.

:::{seealso}
Every type and function used here is described on the API page {doc}`ember.assets </api/assets>`.
:::
