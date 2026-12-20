# Physics

The physics module simulates rigid bodies with box and circle colliders: gravity, collisions,
bouncing and friction. It reports collisions as events and answers ray casts. The simulation is
done by [Box2D](https://box2d.org); no Box2D type appears in the API.

## Setup

```cpp
app.add_plugin(ember::physics::PhysicsPlugin{.settings = {.gravity = {0.0f, 980.0f}}});
```

The plugin steps the simulation in `Stage::FixedUpdate`, 60 times per second of game time by
default. It needs no window, so it also works in tests without the platform plugin.

| `physics::PhysicsSettings` | Default       | Meaning                                                     |
|----------------------------|---------------|-------------------------------------------------------------|
| `gravity`                  | `{0, 980}`    | world units per second squared; y points down               |
| `units_per_meter`          | 100           | scale between world units and the meters of the simulation  |
| `substep_count`            | 4             | substeps per fixed step; more make stacks and fast bodies more accurate |

The simulation is most accurate for bodies from 0.1 to 10 meters, so choose `units_per_meter`
so that a typical body is about one meter. It must not change after the plugin is built;
`gravity` and `substep_count` can change while the game runs.

## Bodies

Every entity with a `Transform`, a `RigidBody` and a `Collider` is a body. It joins the
simulation in the next step and leaves it when it loses one of them or is destroyed:

```cpp
// The ground: never moves
const Entity ground = world.create();
world.add<Transform>(ground, {.position = {0.0f, 300.0f}});
world.add<RigidBody>(ground, {.type = BodyType::Static});
world.add<Collider>(ground, {.shape = ColliderShape::Box, .size = {800.0f, 40.0f}});

// A ball: falls, bounces and rolls
const Entity ball = world.create();
world.add<Transform>(ball, {.position = {0.0f, -200.0f}});
world.add<Velocity>(ball, {.value = {150.0f, 0.0f}});
world.add<RigidBody>(ball, {.mass = 2.0f, .restitution = 0.6f});
world.add<Collider>(ball, {.shape = ColliderShape::Circle, .radius = 16.0f});
```

| `ecs::BodyType` | Moved by                                                             |
|-----------------|----------------------------------------------------------------------|
| `Static`        | nothing: walls and the ground                                        |
| `Dynamic`       | its velocity, gravity and collisions                                 |
| `Kinematic`     | only its velocity; pushes dynamic bodies but is not pushed by them   |

`ecs::RigidBody` also has `friction`, `gravity_scale` (0 turns gravity off for the body) and
`is_rotation_fixed`, for characters that must stay upright.

`ecs::Velocity` is optional. Without one, a body starts at rest and its velocity cannot be read
or set.

### How the components and the simulation meet

In every fixed step the plugin:

1. passes changes the game made to `Transform`, `Velocity`, `RigidBody` and `Collider` since the
   previous step to the simulation;
2. applies impulses given to `apply_impulse()`;
3. advances the simulation by `Time::fixed_delta`;
4. writes the new position, rotation and velocity of every moving body back to its
   `Transform` and `Velocity`;
5. publishes the collision and trigger events of the step.

So a game moves a body by setting its velocity, or teleports it by setting its position, and
reads the result from the same components.

## Colliders

| `ecs::Collider` | Meaning                                                              |
|-----------------|----------------------------------------------------------------------|
| `shape`         | `ColliderShape::Box` or `ColliderShape::Circle`                      |
| `size`          | width and height of a box                                            |
| `radius`        | radius of a circle                                                   |
| `offset`        | center of the shape relative to `Transform::position`                |
| `is_trigger`    | report overlaps instead of pushing the bodies apart                  |
| `layer`, `mask` | collision filtering, see below                                       |

The shape rotates with `Transform::rotation`; `Transform::scale` does not change it.

### Collision layers

`layer` is a bit mask of the layers a collider belongs to, and `mask` the layers it collides
with. Two colliders collide only if the layer of each one is in the mask of the other:

```cpp
constexpr std::uint32_t players = 1 << 0;
constexpr std::uint32_t enemies = 1 << 1;
constexpr std::uint32_t pickups = 1 << 2;

// Enemies hit players, but not each other or the pickups
world.add<Collider>(enemy, {.shape = ColliderShape::Box, .size = {32.0f, 32.0f},
                            .layer = enemies, .mask = players});
```

## Events

The plugin publishes events on the `core::EventBus`, readable in the next frame:

| Event                          | When                                                     |
|--------------------------------|----------------------------------------------------------|
| `physics::CollisionStarted`    | two solid colliders start touching; has the normal       |
| `physics::CollisionEnded`      | they stop touching, or one is destroyed                  |
| `physics::TriggerEntered`      | a solid collider starts overlapping a trigger            |
| `physics::TriggerExited`       | it stops overlapping, or one is destroyed                |

The order of the two entities in a collision is not specified, so check both:

```cpp
for (const auto& hit : world.resource<EventBus>().read<ember::physics::CollisionStarted>())
{
    if ((world.has<Player>(hit.first) && world.has<Spike>(hit.second)) ||
        (world.has<Player>(hit.second) && world.has<Spike>(hit.first)))
    {
        // the player touched a spike
    }
}

for (const auto& entered : world.resource<EventBus>().read<ember::physics::TriggerEntered>())
{
    if (world.has<Coin>(entered.trigger) && world.has<Player>(entered.other))
    {
        world.commands().destroy(entered.trigger);
    }
}
```

## Ray casts and impulses

`physics::raycast` finds the first collider on a line, for example to check for ground under
the feet:

```cpp
const Vec2 feet = transform.position;
if (auto hit = ember::physics::raycast(world, feet, feet + Vec2{0.0f, 40.0f}))
{
    // hit->entity, hit->point, hit->normal, hit->distance
}
```

It sees the bodies as they were after the last fixed step. Triggers and a collider that
contains the start point are not hit; `mask` limits it to some layers.

`physics::apply_impulse` pushes a body like a hit: it changes the velocity by the impulse
divided by the mass, so light bodies fly further:

```cpp
ember::physics::apply_impulse(world, ball, {0.0f, -500.0f});  // kilograms × units per second
```

It is applied in the next fixed step, so it also works for an entity created in the same frame.

:::{seealso}
Every type and function used here is described on the API page {doc}`ember.physics </api/physics>`.
:::
