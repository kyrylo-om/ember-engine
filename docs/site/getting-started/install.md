# Installation

Ember is built from source with CMake. It uses C++26 features that only GCC 16 supports so
far, so the easiest way to build it is the development container, which has the compiler and
all tools.

## Requirements

| Tool                 | Version                                                 |
|----------------------|---------------------------------------------------------|
| Operating system     | Linux on x86-64                                         |
| Compiler             | GCC 16 (`g++-16`)                                       |
| Build system         | CMake 4.2 and Ninja                                     |
| System libraries     | X11 and OpenGL development packages, which Raylib needs |

Raylib, raylib-cpp, Box2D, Dear ImGui, stdexec and Catch2 are downloaded by CMake on the
first configure, so that step needs network access.

## With the development container

The only requirement is Docker. Get the code and run the tests:

```console
$ git clone https://github.com/kyrylo-om/ember-engine.git
$ cd ember-engine
$ ./docker.sh cmake --workflow --preset debug
```

`docker.sh` runs one command in the container. The first run builds the image, which takes a
few minutes. The container gets your display, GPU and audio, so games open their windows as
usual:

```console
$ ./docker.sh ./run.sh            # build and run the sample game
$ ./docker.sh ./run.sh hello      # build and run another example
$ ./docker.sh                     # open a shell in the container
```

Inside the container `build/` is `build/docker/`, so builds made in the container and builds
made by a local compiler never mix.

:::{tip}
`docker.sh` works the same for a game that lives outside this repository: run
`<path to Ember>/docker.sh <command>` from the game's folder.
:::

### With Distrobox

[Distrobox](https://distrobox.it) keeps a container that also sees your home folder, so your
editor and shell tools work in it. Create it once, from the repository root:

```console
$ docker build -t ember-dev:gcc16 docker
$ distrobox create --name ember --image ember-dev:gcc16
$ distrobox enter ember
```

The container uses the same `build/` folder as the host. If that folder was configured
outside the container, configure it again once inside: `cmake --preset debug --fresh`.

## With a local compiler

Install GCC 16, CMake 4.2 and Ninja, and the packages Raylib is built with. On Ubuntu:

```console
$ sudo apt install ninja-build libx11-dev libxrandr-dev libxinerama-dev libxcursor-dev \
    libxi-dev libgl1-mesa-dev
```

Then configure, build and test in one step:

```console
$ cmake --workflow --preset debug
```

Or step by step:

```console
$ cmake --preset debug
$ cmake --build --preset debug
$ ctest --preset debug
```

## Presets

| Preset    | Use                                                                    |
|-----------|------------------------------------------------------------------------|
| `debug`   | Development: checks the contracts of the engine API, no optimization  |
| `release` | Playing and measuring: optimized, contracts are not checked           |

Build output goes to `build/<preset>/`. Editors with CMake support, such as VS Code with CMake
Tools, offer the same presets. Personal presets, for example with another compiler, go into
`CMakeUserPresets.json`, which is not committed.

Warnings are errors. For local experiments, turn this off with
`cmake --preset debug -DEMBER_WARNINGS_AS_ERRORS=OFF`.

## Running the examples

`run.sh` builds one example and runs it, without building or running the tests:

```console
$ ./run.sh                    # yozakura, release build
$ ./run.sh render_demo debug  # another example or preset
```

`benchmark.sh` builds the benchmarks with optimizations and runs them; `./benchmark.sh
particles` runs those of one module.

Next: [write your first game](first-game.md).
