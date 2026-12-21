# Debug tools and logging

The debug module adds a window for looking inside a running game: the entities, an inspector
with the values of their components, statistics, the log and a console. It is drawn with
[Dear ImGui](https://github.com/ocornut/imgui) and meant for development, so games add it only
to their debug builds.

## Setup

Add the plugin after the platform plugin and after every plugin that draws, so the overlay is on
top:

```cpp
app.add_plugin(ember::render::RenderPlugin{});
app.add_plugin(ember::particles::ParticlePlugin{});
#if EMBER_DEBUG
app.add_plugin(ember::debug::DebugPlugin{.settings = {.ui_scale = 1.25f}});
#endif
```

Press the key left of 1 (`` ` ``) to show and hide it.

| `debug::DebugSettings`     | Default       | Meaning                                              |
|----------------------------|---------------|------------------------------------------------------|
| `toggle_key`               | `Key::Grave`  | key that shows and hides the overlay                 |
| `is_visible`               | false         | whether the overlay is shown from the start          |
| `is_terminal_enabled`      | true          | also read console commands from the terminal         |
| `max_log_lines`            | 200           | log messages kept by the overlay                     |
| `are_colliders_outlined`   | true          | outline all colliders while the overlay is shown     |
| `ui_scale`                 | 1             | scale of the text and controls, on top of the monitor's |

## The overlay

The game window shows only the frame rate and, if enabled, the collider outlines, so the game
stays visible. Everything else is in a separate window whose panels can be rearranged or
dragged out into windows of their own:

- **Entities**: the entities of the world; clicking one selects it.
- **Inspector**: the components of the selected entity with the values of their fields. It
  shows every component registered in the `ecs::ComponentRegistry`, so the game's own
  components appear once they are registered. The values can be edited while the game runs.
- **Statistics**: lines the game sets.
- **Log**: the latest log messages, with a console input line.

### Editing values

Every value in the inspector has a control that fits its type: drag a number or click it and
type, tick a flag, choose an enumerator from a list, pick a color. Text is used when you press
Enter. The component changes at once, so the effect is seen in the running game.

- Changes last until the game is closed; they are not saved.
- A system that sets a field every frame overwrites the change. Edit the value the system
  reads instead: for example, not the position of a moving cloud but its speed.
- Lists, asset handles and entities are only shown.
- A mass or a collider size that is not positive is refused with a warning in the log, because
  the physics cannot simulate such a body.

### Statistics

A game adds its own statistics, usually every frame:

```cpp
auto& overlay = world.resource<ember::debug::DebugOverlay>();
overlay.set_stat("particles", std::format("{}", ember::particles::particle_count(world)));
overlay.set_stat("enemies", std::format("{}", enemy_count));
```

While the console input has the focus, keys meant for the game must not act; check
`overlay.is_console_focused()` in the systems that read the keyboard.

## The console

Commands are typed into the overlay or into the terminal the game runs in:

| Command                                    | Does                                               |
|--------------------------------------------|----------------------------------------------------|
| `help`                                     | lists the commands                                 |
| `quit`                                     | asks the application to exit                       |
| `entities`                                 | lists the entities with a name                     |
| `inspect <name>`                           | selects an entity by name and lists its components |
| `log_level <trace\|debug\|info\|warning\|error>` | sets the lowest level of written logs        |
| `ui_scale [factor]`                        | shows or sets the scale of the overlay             |

A game adds its own commands to the `debug::Console` resource:

```cpp
world.resource<ember::debug::Console>().add_command(
    "give_coins", "give_coins <count>: adds coins to the player",
    [](World& world, std::span<const std::string_view> arguments) -> ember::debug::CommandResult
    {
        int count = 0;
        if (arguments.size() != 1 ||
            std::from_chars(arguments[0].data(), arguments[0].data() + arguments[0].size(), count)
                    .ec != std::errc{})
        {
            return std::unexpected{"expected a number of coins"};
        }
        world.resource<Score>().coins += count;
        return std::format("added {} coins", count);
    });
```

A command returns the text to show, or an error. Lines from the terminal arrive on a background
thread and are run on the main thread in `PreUpdate`.

## Logging

The log is in `ember.core` and available everywhere, not only with the debug plugin:

```cpp
ember::core::log_info("loaded {} with {} entities", file, count);
ember::core::log_warning("{} cannot be loaded, using the default", file);
ember::core::log_error("{}: {}", error.path, error.message);
```

The functions take a `std::format` string. Messages go to the standard error stream and to the
overlay. Messages below the level set with `core::set_log_level()` are dropped without being
formatted; the default level is `LogLevel::Info`, so `log_debug` and `log_trace` are silent
until the level is lowered. The log can be written from any thread.

:::{seealso}
Every type and function used here is described on the API pages {doc}`ember.debug </api/debug>` and {doc}`ember.core </api/core>`.
:::
