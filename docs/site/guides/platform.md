# Window, input and audio

The platform module opens the window, reads the keyboard and mouse, draws and plays sound. It
is the only module that uses [Raylib](https://www.raylib.com), and no Raylib type appears in
its API.

## Setup

`platform::PlatformPlugin` must be the first plugin, because other plugins load textures and
sounds while they are built:

```cpp
app.add_plugin(ember::platform::PlatformPlugin{
    .settings = {.window = {.title = "My game", .width = 1280, .height = 720,
                            .is_resizable = true},
                 .clear_color = {33, 24, 50, 255}}});
if (!app.is_running())
{
    return 1;  // no window, for example no display; the reason is in the log
}
```

It inserts these resources:

| Resource              | What it does                                                          |
|-----------------------|-----------------------------------------------------------------------|
| `platform::Window`    | size, title and fullscreen mode of the window                         |
| `platform::Input`     | state of the keyboard and mouse, actions                              |
| `platform::Graphics`  | textures, fonts and drawing                                           |
| `platform::Audio`     | sounds and music; missing if audio is disabled or there is no device |

And these systems: in `PreUpdate` it reads the input, decodes playing music and publishes
`core::ExitRequested` when the window is closed; in `PreRender` it starts the frame with the
clear color; in `PostRender` it shows the frame.

| `platform::WindowSettings` | Default   |                                                     |
|----------------------------|-----------|-----------------------------------------------------|
| `title`                    | `"Ember"` | text in the title bar                               |
| `width`, `height`          | 1280, 720 | size of the drawing area in pixels                  |
| `is_resizable`             | false     | whether the user can resize the window              |
| `is_fullscreen`            | false     | whether the window starts in fullscreen mode        |
| `is_vsync`                 | true      | wait for the monitor refresh, which limits the frame rate and prevents tearing |

## Input

`platform::Input` holds the state of the keyboard and the mouse for the current frame. It
changes once per frame, in `PreUpdate`, so every system of a frame sees the same state.

```cpp
const Input& input = world.resource<Input>();
input.is_key_down(Key::Space);        // held down
input.is_key_pressed(Key::Space);     // went down in this frame
input.is_key_released(Key::Space);    // went up in this frame
input.is_mouse_pressed(MouseButton::Left);
input.mouse_position();               // pixels from the top-left corner of the window
input.mouse_wheel();                  // wheel movement in this frame
input.text();                         // text typed in this frame, for text fields
```

### Actions

Rather than asking for keys, a game binds keys and mouse buttons to **actions**, names it
chooses, and asks for the actions. An action is down while any of its keys is down:

```cpp
Input& input = world.resource<Input>();
input.bind("jump", Key::Space);
input.bind("jump", Key::W);
input.bind("fire", MouseButton::Left);

if (input.is_action_pressed("jump")) { /* ... */ }
const float run = input.axis("left", "right");   // -1, 0 or 1
```

Bindings can change at run time, for example from a settings menu, without touching the code
that reads them. Tests can drive a game by setting the state with `set_key_down()` after
`begin_frame()`, the same way the platform plugin does.

### The mouse in the world

The mouse position is in screen pixels. To find the point of the world under it, convert it
with the view of the active camera:

```cpp
const Vec2 mouse = ember::platform::screen_to_world(ember::render::active_view(world),
                                                    input.mouse_position());
```

## Drawing

Most games draw through the [render module](rendering.md): sprites, shapes and a camera.
`platform::Graphics` is the layer below it, for drawing in screen coordinates, such as a HUD:

```cpp
void draw_hud(World& world)
{
    Graphics& graphics = world.resource<Graphics>();
    graphics.draw_text(std::format("Score: {}", score), {16.0f, 16.0f}, 24.0f, Color::white);
    graphics.draw_rect({{16.0f, 48.0f}, {200.0f, 12.0f}}, Color{65, 43, 107, 255});
}

app.add_system(Stage::Render, "draw_hud", draw_hud);
```

Systems in `Stage::Render` draw in the order they are added, so a HUD added after the render
plugin is drawn on top of the world. `Graphics` also loads textures and fonts from bytes; usually
the [asset manager](assets.md) does that, from files by name.

## Audio

```cpp
if (Audio* audio = world.try_resource<Audio>())
{
    audio->play_sound(jump_sound);
    audio->play_music(theme, /* is_looping */ true);
    audio->set_master_volume(0.5f);
}
```

Sounds are decoded into memory as a whole and suit short effects; music is streamed while it
plays. There is no `Audio` resource when `PlatformSettings::is_audio_enabled` is false or no
audio device can be opened, so games look it up with `try_resource` and run silently without it.

:::{note}
The window, graphics and audio work only on the main thread. Systems that use them must not
declare `core::Access`, so the scheduler never runs them in parallel.
:::

:::{seealso}
Every type and function used here is described on the API page {doc}`ember.platform </api/platform>`.
:::
