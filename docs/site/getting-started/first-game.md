# Your first game

This tutorial builds a small but complete game: a ball that the arrow keys or WASD move around
the window. It shows the parts every Ember game has: an application, plugins, components,
systems and resources. The finished program is the example
[`examples/hello`](https://github.com/kyrylo-om/ember-engine/tree/main/examples/hello), and
every listing on this page is taken from it.

## Create the program

A game is an executable that links the Ember modules it uses. Put it in a folder of its own
in `examples/`:

```text
examples/hello/
├── CMakeLists.txt
└── main.cpp
```

`CMakeLists.txt` links the render module, which brings the modules it depends on: platform,
core, ecs and common.

```{literalinclude} ../../../examples/hello/CMakeLists.txt
:caption: examples/hello/CMakeLists.txt
:language: cmake
```

Add the folder to `examples/CMakeLists.txt` with `add_subdirectory(hello)`. Then
`./run.sh hello` builds and runs it.

## Import the modules

Ember is made of C++ modules, so a game imports them instead of including headers. Every
module has a namespace of the same name, such as `ember::core` for `ember.core`.

```{literalinclude} ../../../examples/hello/main.cpp
:caption: examples/hello/main.cpp
:language: cpp
:start-at: import ember.common;
:end-at: import std;
```

`import std;` makes the whole standard library available.

## Define the components

A component is a plain struct with the data of one aspect of an entity. Ember has components
for common needs, such as `ecs::Transform` for the position and `ecs::Velocity`, and a game
adds its own. Here `Player` marks the entity that the keys move, and `Ball` says how to draw
it:

```{literalinclude} ../../../examples/hello/main.cpp
:caption: examples/hello/main.cpp
:language: cpp
:start-at: /// Marks the entity
:end-before: void create_player
```

Components need no base class, registration or methods. Give their fields default values, so
an entity can get a component without listing every field.

## Create the player

A system is a function that takes the `ecs::World`, which holds all entities, components and
resources. Systems in `Stage::Startup` run once, before the first frame. This one binds the
keys to actions and creates the player entity:

```{literalinclude} ../../../examples/hello/main.cpp
:caption: examples/hello/main.cpp
:language: cpp
:start-at: void create_player
:end-before: void steer_player
```

- `world.resource<Input>()` returns a **resource**, an object that exists once in the world.
  The platform plugin inserts the `Input` resource, and the systems ask it for the state of the
  keys.
- **Actions** such as `"left"` are names the game chooses. The game asks for actions instead of
  keys, so the bindings can change without changing the game code.
- `world.create()` makes an entity, and `world.add<T>()` gives it components. An entity has no
  data of its own; it is only the key under which its components are stored.

## Move the player every frame

Systems in `Stage::Update` run once per frame. `steer_player` turns the keys into the velocity
of the player:

```{literalinclude} ../../../examples/hello/main.cpp
:caption: examples/hello/main.cpp
:language: cpp
:start-at: void steer_player
:end-before: void move_entities
```

`world.view<const Player, Velocity>()` goes over every entity that has both components and
gives references to them through a structured binding. `const` marks the components the
system only reads.

`input.axis("left", "right")` combines two opposite actions into -1, 0 or 1. When Escape is
pressed, the system publishes `core::ExitRequested` on the event bus, and the application
stops after the frame.

`move_entities` moves every entity by its velocity. It uses `core::Time::delta`, the length of
the frame, so the speed does not depend on the frame rate:

```{literalinclude} ../../../examples/hello/main.cpp
:caption: examples/hello/main.cpp
:language: cpp
:start-at: void move_entities
:end-before: void draw_balls
```

`move_entities` knows nothing about the player. It moves any entity with a velocity, and
`steer_player` only sets the velocity of the player. Small systems like these, each doing one
thing over all entities that have certain components, are how an Ember game is organized.

## Draw the ball

The render plugin draws every entity with a sprite, and the shapes that systems add to its
`render::ShapeQueue` in the frame. Here every `Ball` is added as a filled circle:

```{literalinclude} ../../../examples/hello/main.cpp
:caption: examples/hello/main.cpp
:language: cpp
:start-at: void draw_balls
:end-before: "} // namespace"
```

The shapes are drawn through the camera; without a camera entity, the world origin is in the
middle of the window.

## Put it together

`main()` creates the application, adds the plugins and the systems, and runs the main loop:

```{literalinclude} ../../../examples/hello/main.cpp
:caption: examples/hello/main.cpp
:language: cpp
:start-at: int main()
```

- **Plugins** add the systems and resources of an engine module. `PlatformPlugin` opens the
  window and reads the keyboard; it must come first, because other plugins use the window.
  `RenderPlugin` draws the world.
- If the window cannot be opened, for example without a display, the platform plugin logs the
  reason and asks the application to stop, so the game checks `is_running()`.
- Systems of a stage run in the order they are added: first the keys set the velocity, then
  the entities move. `draw_balls` runs in `Stage::PostUpdate`, after all movement, so the ball
  is drawn where it is at the end of the frame.
- `app.run()` runs the startup systems, then frames until an exit is requested.

Build and run it:

```console
$ ./docker.sh ./run.sh hello
```

## Next steps

- Draw images with sprites and move a camera: [Rendering](../guides/rendering.md).
- Let the ball fall and bounce: [Physics](../guides/physics.md).
- Load images and sounds from files: [Assets](../guides/assets.md).
- See what happens inside the loop: [The application](../concepts/application.md).
