# Rendering

The render module draws every entity that has a `Transform` and a `Sprite`, and simple shapes,
through a camera. It draws only what is on the screen and sorts everything by layer.

## Setup

```cpp
app.add_plugin(ember::platform::PlatformPlugin{});
app.add_plugin(ember::render::RenderPlugin{});
```

The plugin inserts `render::RenderSettings`, `render::ActiveCamera` and `render::ShapeQueue`, and
adds one system to `Stage::Render`. Systems that other plugins add to `Stage::Render` later, such
as particles or the debug overlay, draw on top of everything it draws.

## Sprites

A sprite is a texture drawn at the position of its entity, rotated and scaled by its
`Transform`:

```cpp
const auto texture = world.resource<AssetManager>().load_texture("girl.png");

const Entity girl = world.create();
world.add<Transform>(girl, {.position = {0.0f, 0.0f}, .rotation = 0.0f, .scale = {2.0f, 2.0f}});
world.add<Sprite>(girl, {.texture = *texture, .layer = ember::render::layer::world});
```

The image is centered on `Transform::position`. Unscaled, one pixel of the texture is one world
unit.

| `ecs::Sprite`              | Meaning                                                           |
|----------------------------|-------------------------------------------------------------------|
| `texture`                  | texture to draw from; nothing is drawn for a null handle          |
| `source`                   | part of the texture in pixels, for sprite sheets; size 0 is all   |
| `tint`                     | color multiplied with the texture; white draws it unchanged       |
| `layer`                    | draw order; higher layers are drawn on top                        |
| `is_flipped_x`, `is_flipped_y` | mirror the image                                              |

For an animation, change `source` to the next frame of a sprite sheet:

```cpp
sprite.source = {.position = {frame * 32.0f, 0.0f}, .size = {32.0f, 32.0f}};
```

## Layers

Everything is drawn from the lowest layer to the highest. Within a layer, sprites come before
shapes, and shapes keep the order they were added in. `render::layer` names the usual values,
and any other number works too:

| Name                        | Value | For                            |
|-----------------------------|------:|--------------------------------|
| `render::layer::background` |  -100 | sky, far mountains             |
| `render::layer::world`      |     0 | the game world (default)       |
| `render::layer::foreground` |   100 | foliage in front of the player |

## The camera

An entity with an `ecs::Camera` decides which part of the world is on the screen:

```cpp
const Entity camera = world.create();
world.add<Camera>(camera, {.position = {0.0f, 0.0f}, .zoom = 1.0f, .rotation = 0.0f});
world.resource<ember::render::ActiveCamera>().entity = camera;
```

`Camera::position` is the point of the world in the center of the screen; at zoom 2, everything
is drawn twice as large. With several cameras, `ActiveCamera::entity` chooses the one to draw
with; without any camera, the world origin is in the center of the window.

A camera that follows the player runs in `PostUpdate`, after everything has moved:

```cpp
void follow_player(World& world)
{
    const Vec2 target = world.get<Transform>(world.resource<Game>().player).position;
    Camera& camera = world.get<Camera>(world.resource<ember::render::ActiveCamera>().entity);
    const float dt = world.resource<ember::core::Time>().delta.count();
    camera.position += (target - camera.position) * std::min(1.0f, 5.0f * dt);
}
```

`render::active_camera(world)` returns the camera in use, and `render::active_view(world)` its
view, which converts between screen and world coordinates (see
[The mouse in the world](platform.md#the-mouse-in-the-world)).

## Shapes

Rectangles, circles and lines for things that need no texture: selection frames, paths,
debug marks or a whole game made of shapes. Systems add them to the `render::ShapeQueue`
before `Stage::Render`; the render system draws them with the sprites and then clears the
queue, so a shape that stays visible is added every frame:

```cpp
auto& shapes = world.resource<ember::render::ShapeQueue>();
shapes.add({.geometry = ember::render::CircleShape{.center = mouse, .radius = 24.0f,
                                                   .is_outline = true},
            .color = Color::red, .layer = 10});
shapes.add({.geometry = ember::render::LineShape{.from = start, .to = mouse, .thickness = 2.0f},
            .color = Color::green});
shapes.add({.geometry = ember::render::RectShape{.rect = {{-48.0f, -48.0f}, {96.0f, 96.0f}},
                                                 .outline = 3.0f}});
```

Shapes are in world units and drawn through the camera, like sprites.

## Culling

Sprites whose bounds do not overlap the visible area are skipped, so a large world costs only
what is on the screen. The bounds include rotation and scale. To check that culling hides
nothing visible, turn it off:

```cpp
app.add_plugin(ember::render::RenderPlugin{.settings = {.is_culling_enabled = false}});
```

The [render demo](../examples/render-demo.md) draws a grid of about 1600 sprites through a
camera that moves, rotates and zooms.

:::{seealso}
Every type and function used here is described on the API page {doc}`ember.render </api/render>`.
:::
