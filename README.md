# Ember

Ember is a minimalistic 2D game framework written in modern C++ (C++26). A game is an
ordinary C++ program: it links Ember, configures an application, registers its systems
and runs. Windowing, graphics, audio and input are provided by Raylib.

## Repository layout

| Path           | Contents                                                     |
|----------------|--------------------------------------------------------------|
| `engine/`      | The engine library, one folder per module                    |
| `examples/`    | Programs built with Ember: the sample game and small demos   |
| `cmake/`       | CMake helper scripts                                         |
| `docker/`      | Image with the compiler and tools for development            |
| `docs/`        | Conventions and design documents                             |
| `third_party/` | External libraries stored in the repository                  |

Most folders have a short README that explains what belongs there.

## Building

Requirements: Linux, GCC 16 (`g++-16`), CMake 4.2, Ninja, and the X11 and OpenGL
development packages that Raylib is built with. The easiest way to get them is the
[development container](#development-container). To install the packages on Ubuntu instead:

```sh
sudo apt install ninja-build libx11-dev libxrandr-dev libxinerama-dev libxcursor-dev \
    libxi-dev libgl1-mesa-dev
```

Raylib, raylib-cpp, Box2D and stdexec are downloaded by CMake on the first configure, so
that step needs network access.

Configure, build and run the tests in one step:

```sh
cmake --workflow --preset debug
```

Or step by step:

```sh
cmake --preset debug
cmake --build --preset debug
ctest --preset debug
```

To build and run the sample game without the tests, use `./run.sh` (see
[examples](examples/README.md)).

`./benchmark.sh` builds the benchmarks with optimizations and runs them; `./benchmark.sh
particles` runs those of one module. They are separate programs and not part of the tests.

The `release` preset builds with optimizations. Build output goes to `build/<preset>/`.
Editors with CMake support, such as VS Code with CMake Tools, offer the same presets.
Personal presets, for example with another compiler, go into `CMakeUserPresets.json`,
which is not committed.

Warnings are treated as errors. For local experiments this can be turned off with
`cmake --preset debug -DEMBER_WARNINGS_AS_ERRORS=OFF`, but pushed code must build without
warnings.

### Development container

[docker/Dockerfile](docker/Dockerfile) describes an image with the same compiler as CI and
all the tools. [Distrobox](https://distrobox.it) runs it with access to your home folder,
display, GPU and audio, so games open their windows as usual. It needs Linux on x86-64 with
Docker and Distrobox installed.

Create the container once, from the repository root:

```sh
docker build -t ember-dev:gcc16 docker
distrobox create --name ember --image ember-dev:gcc16
```

Then run the commands from this README inside it:

```sh
distrobox enter ember                  # open a shell in the container
distrobox enter ember -- ./run.sh      # or run a single command
```

The container uses the same `build/` folder as the host. If that folder was configured
outside the container, configure it again once inside: `cmake --preset debug --fresh`.

When the Dockerfile changes, remove the container with `distrobox rm ember`, then build the
image and create the container again.

## Conventions

Read these before writing code:

- [Coding conventions](docs/conventions/coding.md)
- [Workflow and git](docs/conventions/workflow.md)
