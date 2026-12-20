# Architecture

Ember is a library of C++ modules in layers. A game links the modules it needs, adds their
plugins to an application, and writes its own components and systems.

## Layers

```mermaid
flowchart TB
    game(["Your game"]):::accent
    subgraph services ["Services"]
        direction LR
        platform ~~~ assets ~~~ debug
    end
    subgraph systems ["Systems"]
        direction LR
        animation ~~~ physics ~~~ particles ~~~ render
    end
    core["<b>core</b><br>application, main loop, scheduler, events, log, threads"]
    ecs["<b>ecs</b><br>entities, components, views, resources, commands"]
    common["<b>common</b><br>Vec2, Rect, Color, handles, reflection helpers, JSON"]
    game --> services & systems
    services & systems --> core
    core --> ecs --> common
    classDef accent stroke-width:2px
```

Each arrow points to the layer a module depends on.

Lower layers know nothing about higher ones. **Services** own resources that other code
calls, such as the window or the loaded textures. **Systems** run every frame over
components, such as physics over rigid bodies. Services and systems do not depend on each
other, except on `platform` for drawing, audio and GPU resources.

| Module                                    | Depends on         | API                                  |
|-------------------------------------------|--------------------|--------------------------------------|
| `common`                                  | -                  | {doc}`ember.common </api/common>`    |
| `ecs`                                     | `common`           | {doc}`ember.ecs </api/ecs>`          |
| `core`                                    | `ecs`              | {doc}`ember.core </api/core>`        |
| `platform`                                | `core`             | {doc}`ember.platform </api/platform>`|
| `animation`                               | `core`             | {doc}`ember.animation </api/animation>` |
| `physics`                                 | `core`             | {doc}`ember.physics </api/physics>`  |
| `assets`                                  | `core`, `platform` | {doc}`ember.assets </api/assets>`    |
| `debug`                                   | `core`, `platform` | {doc}`ember.debug </api/debug>`      |
| `particles`                               | `core`, `platform` | {doc}`ember.particles </api/particles>` |
| `render`                                  | `core`, `platform` | {doc}`ember.render </api/render>`    |

A module also depends on everything its dependencies depend on, so a game that links
`ember::render` can import `ember.platform`, `ember.core`, `ember.ecs` and `ember.common` too.

## Third-party libraries stay inside

Only `platform` uses [Raylib](https://www.raylib.com), and only `physics` uses
[Box2D](https://box2d.org). Both are used in the implementation files, never in the module
interfaces, so no Raylib or Box2D type appears in the API. The one exception is `debug`,
which draws its tools with [Dear ImGui](https://github.com/ocornut/imgui) on top of Raylib,
also only in its implementation.

This keeps the API small and lets an implementation change without changing games: the
game sees `platform::Graphics` and `ecs::RigidBody`, not Raylib textures or Box2D bodies.

## One name per module

Every module has the same name everywhere. For the folder `engine/systems/physics/`:

| What           | Name               |
|----------------|--------------------|
| CMake target   | `ember::physics`   |
| C++ module     | `ember.physics`    |
| Namespace      | `ember::physics`   |

`common` is the exception: its namespace is `ember`, because its types are used everywhere.

## Inside a module

```text
<module>/
├── CMakeLists.txt
├── README.md
├── <module>.cppm             primary module interface
├── <partition>.cppm          interface partitions
├── src/                      implementation units
├── tests/                    unit tests
└── benchmarks/               benchmarks, in modules where speed is measured
```

The primary interface `export import`s its partitions, so `import ember.ecs;` gives the
whole module. The API reference has one section per partition, for example `ember.ecs:world`
on the page {doc}`/api/ecs`.

## How a game uses the modules

A game is an `core::Application` with plugins. Each plugin is a struct whose fields are the
settings of its module, and whose `build()` adds the module's resources and systems:

```cpp
ember::core::Application app;
app.add_plugin(ember::platform::PlatformPlugin{});   // window, input, drawing, audio
app.add_plugin(ember::assets::AssetsPlugin{});       // asset catalog and manager
app.add_plugin(ember::physics::PhysicsPlugin{});     // rigid bodies
app.add_plugin(ember::render::RenderPlugin{});       // sprites and shapes
app.add_plugin(ember::particles::ParticlePlugin{});  // particle emitters
app.add_plugin(ember::debug::DebugPlugin{});         // debug window, last so it is on top
app.add_system(Stage::Update, "play", play);         // the game's own systems
app.run();
```

The order matters in two ways: `PlatformPlugin` comes first, because the others use the window
while they are built, and systems that draw run in the order their plugins were added. See
[The application](application.md).
