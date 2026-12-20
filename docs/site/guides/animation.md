# Animation

The animation module moves pictures and values over time. **Sprite animations** flip through
the frames of a sprite sheet, for walk cycles, flames or explosions. **Tweens** change the
position, rotation, scale or tint of an entity from one value to another along a curve, for
moving platforms, popping pickups or fading sprites.

## Setup

```cpp
app.add_plugin(ember::animation::AnimationPlugin{});
```

The plugin adds two systems to `Stage::PostUpdate`, after the game logic of `Stage::Update`.
A clip played or a tween started in `Update` shows in the same frame. The module needs neither
a window nor the render plugin, so animations also run in tests; the render plugin draws the
result.

## Sprite animations

A sprite sheet holds the frames of an animation side by side in one texture. An
`ecs::SpriteAnimation` next to the `ecs::Sprite` of an entity plays named clips of those frames
by changing `Sprite::source`:

```{mermaid}
flowchart LR
    sheet["sprite sheet<br>frames on a grid"] --> clip["clip 'run'<br>frames 4 to 7, 0.1 s each"]
    clip --> anim["SpriteAnimation<br>clip and time"]
    anim -->|"every frame"| sprite["Sprite::source<br>the frame that is due"]
```

Clips on a grid, the usual layout, come from `animation::grid_clip()`. Frames are counted row by
row from the top left:

```cpp
using ember::animation::grid_clip;

constexpr Vec2 frame_size{32.0f, 32.0f};
world.add<Sprite>(hero, {.texture = *sheet});
world.add<SpriteAnimation>(hero, {
    .clips = {
        grid_clip({.name = "idle", .frame_size = frame_size, .columns = 4,
                   .first_frame = 0, .frame_count = 4}),
        grid_clip({.name = "run", .frame_size = frame_size, .columns = 4,
                   .first_frame = 4, .frame_count = 4,
                   .frame_duration = std::chrono::duration<float>{0.08f}}),
        grid_clip({.name = "die", .frame_size = frame_size, .columns = 4,
                   .first_frame = 8, .frame_count = 4, .is_looping = false}),
    },
});
```

A clip is plain data, so frames can also be listed by hand, each with its own duration, for
sheets that are not a grid or frames that stay longer:

```cpp
const ecs::AnimationClip blink{
    .name = "blink",
    .frames = {{.source = {{0, 0}, {32, 32}}, .duration = std::chrono::duration<float>{2.0f}},
               {.source = {{32, 0}, {32, 32}}, .duration = std::chrono::duration<float>{0.1f}}},
};
```

| `ecs::SpriteAnimation` | Meaning                                                         |
|------------------------|-----------------------------------------------------------------|
| `clips`                | the clips the entity can play                                   |
| `clip`                 | name of the clip that plays; empty plays the first clip         |
| `time`                 | position in the clip                                            |
| `speed`                | 2 plays twice as fast, 0 stands still                           |
| `is_playing`           | false pauses on the current frame                               |

### Switching clips

`animation::play()` starts another clip from its beginning. Playing the clip that already plays
changes nothing, so a game can call it every frame from the state of a character:

```cpp
void choose_clip(World& world)
{
    for (auto [entity, player, animation] : world.view<const Player, SpriteAnimation>())
    {
        const bool is_running = std::abs(player.speed) > 0.0f;
        [[maybe_unused]] const bool found =
            ember::animation::play(animation, is_running ? "run" : "idle");
    }
}
```

`play()` returns false, and leaves the animation as it is, if there is no clip with that name.

### When a clip ends

A clip that does not loop stops on its last frame. In that frame the plugin publishes an
`animation::AnimationFinished` event, which systems can read in the next frame, for example to
remove an explosion or go back to the idle clip:

```cpp
void after_attacks(World& world)
{
    for (const auto& finished : world.resource<EventBus>().read<AnimationFinished>())
    {
        if (finished.clip == "attack" && world.is_alive(finished.entity))
        {
            auto& animation = world.get<SpriteAnimation>(finished.entity);
            [[maybe_unused]] const bool found = ember::animation::play(animation, "idle");
        }
    }
}
```

### Scenes and the inspector

`SpriteAnimation` is an engine component in the `ComponentRegistry`, so scenes save and load it
with its clips, and the debug inspector shows it:

```json
"SpriteAnimation": {
    "clips": [{"name": "flicker", "frames": [
        {"source": {"position": {"x": 0, "y": 0}, "size": {"x": 32, "y": 32}}, "duration": 0.1},
        {"source": {"position": {"x": 32, "y": 0}, "size": {"x": 32, "y": 32}}, "duration": 0.1}
    ]}]
}
```

## Tweens

A tween changes one value of an entity from a start to an end value over a duration. The
functions `move_to()`, `rotate_to()`, `scale_to()` and `tint_to()` start a tween from the
current value:

```cpp
using ember::animation::TweenOptions;
using ember::ecs::Easing;

// Slide a door open in half a second
ember::animation::move_to(world, door, {320.0f, 96.0f},
                          {.duration = std::chrono::duration<float>{0.5f},
                           .easing = Easing::CubicInOut});

// Pop a coin up, then fade it out after a short delay
ember::animation::scale_to(world, coin, {1.5f, 1.5f}, {.easing = Easing::BackOut});
ember::animation::tint_to(world, coin, Color{255, 255, 255, 0},
                          {.delay = std::chrono::duration<float>{0.3f}, .name = "coin gone"});
```

An entity can run one tween per value at the same time: a move, a turn, a scale and a tint. A
new tween of a value replaces the one that runs. `stop_tweens()` stops all of them where they
are.

| `animation::TweenOptions` | Default    | Meaning                                         |
|---------------------------|------------|-------------------------------------------------|
| `duration`                | 0.3 s      | time from the current value to the target       |
| `delay`                   | 0          | time before the value starts to change          |
| `easing`                  | `QuadOut`  | curve of the change                             |
| `repeat`                  | `Once`     | `Once`, `Loop` or `PingPong`                    |
| `name`                    | empty      | reported in `TweenFinished`                     |

### Curves

The easing curve decides how the value gets from start to end. `Linear` moves at a constant
speed. "In" curves start slowly, "Out" curves end slowly, "InOut" curves do both; `Quad`,
`Cubic` and `Sine` say how strongly. Three curves have character:

| Curve        | What it does                                                | Good for                     |
|--------------|-------------------------------------------------------------|------------------------------|
| `BackOut`    | overshoots the end value a little and comes back            | buttons, pickups that pop    |
| `ElasticOut` | swings around the end value like a spring                   | springy UI, wobbling objects |
| `BounceOut`  | bounces on the end value like a dropped ball                | things that land             |

`animation::ease()` gives the value of a curve directly, for code that animates something else,
such as the volume of a sound.

### Repeating

`TweenRepeat::Loop` starts the tween again from its start value, `TweenRepeat::PingPong` goes
back and forth, both until the tween is stopped. A slow `PingPong` makes things breathe:

```cpp
ember::animation::scale_to(world, crystal, {1.1f, 1.1f},
                           {.duration = std::chrono::duration<float>{1.2f},
                            .easing = Easing::SineInOut,
                            .repeat = ember::ecs::TweenRepeat::PingPong});
```

### When a tween ends

When a tween that runs once reaches its end value, it is removed and the plugin publishes an
`animation::TweenFinished` event with the entity and the name of the tween:

```cpp
for (const auto& finished : world.resource<EventBus>().read<TweenFinished>())
{
    if (finished.name == "coin gone")
    {
        world.commands().destroy(finished.entity);
    }
}
```

Tweens are short-lived, so `ecs::Tweens` is not in the `ComponentRegistry`: scenes do not save
running tweens. For a tween with its own start value, build an `ecs::Tween` and pass it to
`start_tween()`.

```{note}
A tween writes the `Transform` directly. On an entity with a dynamic `RigidBody`, physics moves
the body as well, and the two fight. Tween kinematic bodies or entities without physics.
```

```{seealso}
Every type and function used here is described on the API pages {doc}`/api/animation` and
{doc}`/api/ecs`. The {doc}`render demo </examples/render-demo>` uses both kinds of animation.
```
