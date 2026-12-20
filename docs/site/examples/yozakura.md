# Yozakura

*Yozakura* ("cherry blossoms at night") is a small game that uses every module of the engine. A
girl runs and jumps under falling petals and catches spirit flames that drift down from the sky.
Every spirit that reaches the ground costs a life.

Source: [`examples/yozakura`](https://github.com/kyrylo-om/ember-engine/tree/main/examples/yozakura).

## Run it

```console
$ ./docker.sh ./run.sh              # release build
$ ./docker.sh ./run.sh yozakura debug  # with the debug overlay
```

| Key                         | Does              |
|-----------------------------|-------------------|
| A, D or ←, →                | run               |
| Space, W or ↑               | jump              |
| Shift or J                  | dash              |
| M                           | mute              |
| Enter                       | restart           |
| `` ` `` (debug build)       | debug overlay     |
| Escape                      | quit              |

## What it uses

| Module      | In the game                                                                   |
|-------------|-------------------------------------------------------------------------------|
| `platform`  | the window, actions for the keys, sound effects and music                      |
| `physics`   | the girl is a dynamic body; gravity, the ground and the walls move her; a ray cast finds the ground under her feet |
| `core`      | the game's own events for caught and lost spirits, on the event bus           |
| `render`    | the animated sprite sheet of the girl, the scenery in layers, a camera that follows her |
| `particles` | the petals, the spirit flames, and bursts when a spirit is caught             |
| `debug`     | the overlay, added only to the debug build                                    |

## Pictures and sounds made in code

The game needs no asset files. `art.cppm` draws the sprite sheet of the girl and the scenery
into images, which become textures when the game starts. `sound.cppm` computes the sound effects
and the music as the contents of WAV files, which the audio service loads like files from disk.
Both are C++ modules of the game, next to `main.cpp`.

## How it is organized

`main()` adds the plugins and about twenty small systems, each doing one thing:

```{literalinclude} ../../../examples/yozakura/main.cpp
:caption: examples/yozakura/main.cpp
:language: cpp
:start-at: int main()
```

The debug plugin is added only when `EMBER_DEBUG` is set, which `CMakeLists.txt` does for the
debug build:

```{literalinclude} ../../../examples/yozakura/CMakeLists.txt
:caption: examples/yozakura/CMakeLists.txt
:language: cmake
:start-at: "# The debug overlay"
:end-at: target_compile_definitions
```
