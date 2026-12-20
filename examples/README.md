# Examples

Programs built with Ember. Each example is a separate folder and executable:

```text
examples/<name>/
├── CMakeLists.txt
├── main.cpp
└── assets/        images, sounds and scenes embedded into the executable
```

The sample game, which uses every module, is the final test of the engine. Smaller
examples are used to try out a single module during development.

## Examples

| Name          | What it shows                                                                  |
|---------------|--------------------------------------------------------------------------------|
| `yozakura`    | A small game on all modules: input, physics, events, render, particles, debug  |
| `hello`       | The smallest complete game, explained line by line in the documentation        |
| `render_demo` | Render: sprites, a moving camera, culling, layers, shapes; the debug overlay;  |
|               | animation: sprite sheet clips, tweens, finish events; assets: embedded files,  |
|               | files from disk, scenes and saving, JSON settings                              |

An example may have more source files than `main.cpp`; `yozakura` keeps its pictures and
sounds, which are made in code, in two modules of their own.

`run.sh` in the repository root builds one example and runs it, without building or running
the tests:

```sh
./run.sh                  # yozakura, release build
./run.sh yozakura debug   # another example or preset
```

Without a local GCC 16, run it in the development container: `./docker.sh ./run.sh render_demo`
(see the [README](../README.md#development-container)).
