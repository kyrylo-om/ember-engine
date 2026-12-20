# The application

`core::Application` owns the world and the scheduler and runs the main loop. A game creates
one, adds plugins and systems, and calls `run()`.

```cpp
ember::core::Application app{{.worker_threads = 0}};
app.add_plugin(ember::platform::PlatformPlugin{});
app.add_system(Stage::Update, "play", play);
app.run();
```

From the start, the world contains three resources: `core::Time`, the `core::EventBus` and the
`ecs::ComponentRegistry`. Everything else comes from plugins and the game.

## Plugins

A plugin adds a group of systems and resources, usually one engine module. Any type with a
member function `void build(Application& app) const` is a plugin (the concept
`core::Plugin`), so a plugin is usually a struct whose fields are its settings:

```cpp
app.add_plugin(ember::physics::PhysicsPlugin{.settings = {.gravity = {0.0f, 1500.0f}}});
```

`add_plugin()` calls `build()` at once. That is why the order matters: `PlatformPlugin`
must be first, because other plugins load textures and sounds while they are built, and
plugins that draw add their systems to `Stage::Render` in the order they are added.

A game can split itself into plugins the same way:

```cpp
struct EnemiesPlugin
{
    int max_enemies = 20;

    void build(ember::core::Application& app) const
    {
        app.world().insert_resource(EnemySettings{max_enemies});
        app.add_system(Stage::Update, "spawn_enemies", spawn_enemies);
        app.add_system(Stage::Update, "chase_player", chase_player);
    }
};
```

## Stages

Every frame is split into stages, and every system belongs to one. Within a stage, systems run
in the order they were added.

```mermaid
flowchart TB
    startup(["<b>Startup</b><br>once, before the first frame"]):::accent
    subgraph frame ["Every frame"]
        direction LR
        subgraph simulate ["Update the game"]
            direction TB
            pre["<b>PreUpdate</b><br>keyboard and mouse"]
            fixed["<b>FixedUpdate</b><br>physics, 0 to 5 times"]
            update["<b>Update</b><br>game logic, particles"]
            post["<b>PostUpdate</b><br>camera, shapes, cleanup"]
            pre --> fixed --> update --> post
        end
        subgraph draw ["Draw the frame"]
            direction TB
            prerender["<b>PreRender</b><br>start the frame image"]
            render["<b>Render</b><br>sprites, particles, overlay"]
            postrender["<b>PostRender</b><br>show the image"]
            prerender --> render --> postrender
        end
        simulate --> draw
    end
    shutdown(["<b>Shutdown</b><br>once, after the last frame"]):::accent
    startup --> frame -- exit requested --> shutdown
    classDef accent stroke-width:2px
```

| Stage         | Runs                          | Typical systems                                  |
|---------------|-------------------------------|--------------------------------------------------|
| `Startup`     | once                          | open the window, load assets and scenes          |
| `PreUpdate`   | every frame                   | read input, run console commands                 |
| `FixedUpdate` | 0 or more times per frame     | physics                                          |
| `Update`      | every frame                   | game logic, particle simulation                  |
| `PostUpdate`  | every frame                   | camera movement, queueing shapes, cleanup        |
| `PreRender`   | every frame                   | start the frame image                            |
| `Render`      | every frame                   | draw sprites, particles, the debug overlay       |
| `PostRender`  | every frame                   | show the image                                   |
| `Shutdown`    | once                          | release resources                                |

After each stage, the commands that its systems recorded are applied, so the next stage sees
the entities they created (see [Commands](ecs.md#commands)).

## One frame

`run()` measures the time since the previous frame with `std::chrono::steady_clock` and runs
a frame with it, until an exit is requested. Every frame:

1. Makes the events published during the previous frame readable on the event bus. If one of
   them is `core::ExitRequested`, this frame is the last.
2. Limits the frame time to `ApplicationConfig::max_frame_time` (0.25 s), so a breakpoint
   does not make the game jump, and works out how many fixed steps to run (see below).
3. Updates the `core::Time` resource.
4. Runs `PreUpdate`, then `FixedUpdate` once per fixed step, then `Update`, `PostUpdate`,
   `PreRender`, `Render` and `PostRender`.

## Fixed time step

Physics must advance by the same step every time to stay stable, but frames take different
times. `FixedUpdate` therefore runs a whole number of fixed steps per frame, and the time that
is not enough for a full step is kept for the next frame:

| With a step of 16.7 ms | Frame 1 | Frame 2 | Frame 3 | Frame 4 |
|------------------------|--------:|--------:|--------:|--------:|
| Frame time             | 10.0 ms | 20.0 ms | 12.0 ms | 16.7 ms |
| Fixed steps            |       0 |       1 |       1 |       1 |
| Time kept              | 10.0 ms | 13.3 ms |  8.6 ms |  8.6 ms |

So the simulation advances by the same total time as the real clock. At most
`max_fixed_steps` (5) steps run in one frame; time beyond that is dropped, so one slow frame
does not cause even slower ones after it.

Systems in `FixedUpdate` use `Time::fixed_delta`; all other systems use `Time::delta`.
`Time::fixed_alpha` is the part of a step that has passed but is not simulated yet, from 0 to 1,
for drawing between the last two steps.

## Settings

`core::ApplicationConfig`:

| Field              | Default    | Meaning                                                    |
|--------------------|------------|------------------------------------------------------------|
| `fixed_step`       | 1/60 s     | duration of one `FixedUpdate` step                         |
| `max_frame_time`   | 0.25 s     | longest frame time passed to the systems                   |
| `max_fixed_steps`  | 5          | most fixed steps per frame                                 |
| `worker_threads`   | 1          | threads for parallel systems; 0 is one per hardware thread |

See [Systems and scheduling](systems.md) for `worker_threads`.

## Stopping

The application stops after the frame in which `core::ExitRequested` becomes readable, or after
`request_exit()`. The platform plugin publishes the event when the window is closed; a game
publishes it to quit:

```cpp
world.resource<ember::core::EventBus>().publish(ember::core::ExitRequested{});
```

## Tests without a window

`update(frame_time)` runs one frame as if the given time had passed, so tests and benchmarks
run the real loop without a clock or a window:

```cpp
ember::core::Application app;
app.add_plugin(ember::physics::PhysicsPlugin{});
// ... create bodies
app.update(ember::core::Seconds{1.0f / 60.0f});
```

:::{seealso}
Every type and function used here is described on the API page {doc}`ember.core </api/core>`.
:::
