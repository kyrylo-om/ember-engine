# Render demo

The render demo draws a grid of spinning sprites through a camera that the keys move, and marks
the mouse with shapes. Animated flames from a sprite sheet burn at the corners of the scene, and
tweens make them breathe and spread the scene apart. It is also the example of how a game uses
its files: embedded asset files, files read from disk while the game runs, a scene, saving and
loading, and settings in JSON.

Source: [`examples/render_demo`](https://github.com/kyrylo-om/ember-engine/tree/main/examples/render_demo).

## Run it

```console
$ ./docker.sh ./run.sh render_demo
```

| Key                 | Does                                                        |
|---------------------|-------------------------------------------------------------|
| W A S D             | move the camera                                             |
| Q, E                | rotate the camera                                           |
| mouse wheel         | zoom                                                        |
| Space               | play a sound                                                |
| F                   | flip all sprites                                            |
| G                   | flare the flames once                                       |
| T                   | spread the sprites of the scene apart, or bring them back   |
| R                   | read `assets/` from disk again and rebuild the demo         |
| F5, F9              | save the scene to `assets/_quicksave.json`, load it back    |
| `` ` ``             | show the debug overlay                                      |
| Escape              | quit                                                        |

## What you will see

A grid of 40 by 40 checkered sprites in three colors and sizes on three layers, all spinning.
The nine sprites in the middle and the camera come from a scene file; the rest of the grid is
created in code. A red circle follows the mouse, a green line joins it to the world origin, and
a white frame marks the origin. Four flames burn on the corners around the nine sprites in the
middle, each a little out of step with the others, and slowly grow and shrink. The debug
overlay shows the number of sprites, the zoom and the name of the texture the sprites were
loaded from.

Try this:

1. Move away from the start with WASD and zoom out, then press **F5**.
2. Press **R**: the demo reads its files from disk again and starts over, with the camera back
   where `scene.json` puts it.
3. Press **F9**: the saved scene comes back, with the camera where you left it.
4. While the demo runs, change `grid_size` in `examples/render_demo/assets/settings.json` or
   edit `checker.png`, then press **R**.
5. Press **G** and watch the flames flare up once and burn on. Press **T** twice, quickly: the
   second press turns the sprites around in the middle of their way.

## The files

```text
examples/render_demo/
├── main.cpp
└── assets/
    ├── checker.png      the texture of every sprite
    ├── flame.png        the sprite sheet of the flames: 4 x 3 frames of 32 x 32 pixels
    ├── beep.wav         the sound of Space
    ├── scene.json       the camera and the nine sprites in the middle
    └── settings.json    speeds and the size of the grid
```

## How it works

### Embedding the files

Every file is embedded with `#embed`, so the executable runs on its own, from any folder:

```{literalinclude} ../../../examples/render_demo/main.cpp
:caption: examples/render_demo/main.cpp
:language: cpp
:start-at: constexpr unsigned char checker_png[]
:end-before: constexpr std::string_view texture_file
```

At startup the demo adds them to the asset catalog under their file names:

```{literalinclude} ../../../examples/render_demo/main.cpp
:caption: examples/render_demo/main.cpp
:language: cpp
:start-at: void add_embedded_files
:end-before: // Settings that cannot be read
```

### Settings from JSON

`settings.json` is read into a plain struct with `ember::from_json`, which needs no code for
that struct. Members missing in the file keep the defaults of the struct:

```{literalinclude} ../../../examples/render_demo/main.cpp
:caption: examples/render_demo/main.cpp
:language: cpp
:start-at: /// Settings read from settings.json
:end-before: /// What the demo has loaded
```

```{literalinclude} ../../../examples/render_demo/assets/settings.json
:caption: examples/render_demo/assets/settings.json
:language: json
```

A file with a mistake is reported with the path of the wrong value, and the demo goes on with
the defaults:

```{literalinclude} ../../../examples/render_demo/main.cpp
:caption: examples/render_demo/main.cpp
:language: cpp
:start-at: DemoSettings read_settings
:end-before: Handle<ember::Sound> load_beep
```

### The scene and a component of the demo

`scene.json` holds the camera and the nine sprites in the middle. They have the demo's own
`Spin` component:

```{literalinclude} ../../../examples/render_demo/main.cpp
:caption: examples/render_demo/main.cpp
:language: cpp
:start-at: /// Rotates the sprite of its entity
:end-before: /// Position of an entity of the scene
```

```json
{"Name": {"value": "camera"}, "Camera": {}},
{
    "Name": {"value": "sprite 1,-1"},
    "Transform": {"position": {"x": 96, "y": -96}},
    "Sprite": {"texture": "checker.png", "tint": {"r": 240, "g": 140, "b": 60}},
    "Spin": {"speed": 0.5}
}
```

The scene can contain `Spin` because the demo registers the type before it loads the scene:

```cpp
world.resource<ember::ecs::ComponentRegistry>().register_component<Spin>();
```

Loading the scene replaces the entities of the previous one, and only if the new one loads
without errors:

```{literalinclude} ../../../examples/render_demo/main.cpp
:caption: examples/render_demo/main.cpp
:language: cpp
:start-at: void load_scene_file
:end-before: // Fills the grid around the scene
```

### Reading the files from disk

**R** reads the `assets/` folder over the embedded files. Files with the same name replace the
embedded ones, so everything the demo loads afterwards comes from disk. The texture and the sound
are decoded again, which makes the handles of the old sprites stale, so the whole demo is built
anew:

```{literalinclude} ../../../examples/render_demo/main.cpp
:caption: examples/render_demo/main.cpp
:language: cpp
:start-at: void reload_from_disk
:end-before: // Saves only the entities of the scene
```

### Saving and loading

**F5** saves only the entities of the scene; the grid is created in code anyway. **F9** reads the
file into the catalog and loads it like the scene file:

```{literalinclude} ../../../examples/render_demo/main.cpp
:caption: examples/render_demo/main.cpp
:language: cpp
:start-at: void quicksave
:end-before: void flare_flames
```

The saved file starts with `_`, which the repository's `.gitignore` ignores, so saves are never
committed.

### Animation

The flames play clips of `flame.png`, a sheet of 4 by 3 frames. The first two rows are the
looping clip "burn", the third row the clip "flare", which plays once. `grid_clip()` cuts both
from the grid, and a scale tween that goes back and forth makes every flame breathe:

```{literalinclude} ../../../examples/render_demo/main.cpp
:caption: examples/render_demo/main.cpp
:language: cpp
:start-at: // The clips of flame.png
:end-before: // Builds the demo from the files
```

**G** plays "flare". When it ends, the animation plugin publishes an `AnimationFinished` event,
and `after_flares` switches the flame back to "burn". **T** moves every sprite of the scene to a
point further from the middle, or back to where the scene file put it, with a curve that
overshoots a little. Each sprite starts a little after the one before:

```{literalinclude} ../../../examples/render_demo/main.cpp
:caption: examples/render_demo/main.cpp
:language: cpp
:start-at: void flare_flames
:end-before: bool is_typing
```

A new `move_to()` replaces the tween that runs, from wherever the sprite is, so pressing **T**
again in the middle of the way turns the sprites around smoothly.

### The systems

```{literalinclude} ../../../examples/render_demo/main.cpp
:caption: examples/render_demo/main.cpp
:language: cpp
:start-at: int main()
```

- `handle_keys`, `move_camera`, `spin_sprites` and `after_flares` run in `Update`. The animation
  plugin runs its systems in `PostUpdate`, so a clip played or a tween started in `Update` shows
  in the same frame.
- `mark_mouse` runs in `PostUpdate`, after the camera has moved, so the shapes stay under the
  mouse.
- `draw_help` is added to `Render` after the render plugin, so the help text is drawn over the
  sprites; the debug plugin comes last, so the overlay is on top of everything.

## Related

- [Assets](../guides/assets.md), [Scenes](../guides/scenes.md),
  [JSON and settings](../guides/json.md)
- [Rendering](../guides/rendering.md), [Animation](../guides/animation.md)
