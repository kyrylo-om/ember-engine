# Entities and components

Ember stores game objects in an entity component system (ECS). The data of a game object is
split into **components**, plain structs such as a position or a sprite. An **entity** is
only an ID under which components are stored. **Systems** are functions that run every frame
over all entities that have certain components.

| Entity | `Transform` | `Velocity` | `Sprite` | `Player` | What it is |
|--------|:-----------:|:----------:|:--------:|:--------:|------------|
| 0      | ✓           | ✓          | ✓        | ✓        | the player |
| 1      | ✓           |            | ✓        |          | a tree     |
| 2      | ✓           | ✓          | ✓        |          | a bird     |

A system that moves things asks for every entity with a `Transform` and a `Velocity` and gets
the player and the bird. It does not care what they are, so new kinds of objects need no new
code, only a new combination of components.

All of it lives in the `ecs::World`, which every system receives.

## Entities

```cpp
const Entity tree = world.create();
world.is_alive(tree);  // true
world.destroy(tree);   // removes all its components too
world.is_alive(tree);  // false
```

An `ecs::Entity` is an index and a generation. When an entity is destroyed, its index can be
reused, but with a new generation, so an old copy of the entity is detected as stale instead
of referring to the new one. A default-constructed entity is `ecs::null_entity`, which is never
alive.

## Components

Any plain struct can be a component, including the game's own types:

```cpp
struct Health
{
    int current = 100;
    int max = 100;
};

world.add<Transform>(player, {.position = {64.0f, 32.0f}});
world.add<Health>(player);                     // default values
world.get<Health>(player).current -= 10;       // must exist
if (Health* health = world.try_get<Health>(enemy))
{
    // only if the enemy has one
}
world.has<Health>(player);                     // true
world.remove<Health>(player);
```

Adding, getting and removing a component take constant time. `get` checks that the entity has
the component only in debug builds, where a missing component stops the program with a
contract violation; use `try_get` where the component may be missing.

### Engine components

| Component           | Purpose                                   | Used by                    |
|---------------------|-------------------------------------------|----------------------------|
| `ecs::Name`         | readable name for tools and scenes        | debug, scenes              |
| `ecs::Transform`    | position, rotation, scale                 | everything that is placed  |
| `ecs::Velocity`     | linear and angular velocity               | physics                    |
| `ecs::RigidBody`    | how physics moves the entity              | physics                    |
| `ecs::Collider`     | box or circle collision shape             | physics, debug outlines    |
| `ecs::Sprite`       | texture, tint, layer, flips               | render                     |
| `ecs::SpriteAnimation` | clips of frames from a sprite sheet    | animation                  |
| `ecs::Tweens`       | running changes of transform and tint     | animation                  |
| `ecs::Parallax`     | shift of far and near layers              | render                     |
| `ecs::Camera`       | the part of the world on the screen       | render, particles          |
| `ecs::Emitter`      | particle emitter settings                 | particles                  |

Their units are the same everywhere: positions in world units with y pointing down, angles in
radians clockwise, times in seconds. One world unit is one pixel at zoom 1.

## Views

A view goes over every entity that has all the given components. Each element is the entity
followed by references to its components, so views are used with structured bindings:

```cpp
for (auto [entity, velocity, transform] : world.view<const Velocity, Transform>())
{
    transform.position += velocity.value * dt;
}
```

A `const` component type gives a `const` reference. Mark the components a system only reads;
it documents the system, and the [scheduler](systems.md) uses the same information.

:::{warning}
Creating or destroying entities, or adding or removing components of the viewed types, while
iterating a view invalidates it. Record such changes as commands instead.
:::

## Commands

`world.commands()` records changes and applies them later, after the current stage:

```cpp
for (auto [entity, health] : world.view<const Health>())
{
    if (health.current <= 0)
    {
        world.commands().destroy(entity);
    }
}
```

`commands().create()` returns the new entity at once, so later commands can give it
components, but it becomes alive only when the commands are applied:

```cpp
ember::ecs::Commands& commands = world.commands();
const Entity spark = commands.create();
commands.add<Transform>(spark, {.position = position});
commands.add<Emitter>(spark, {.burst_count = 40, .is_emitting = false});
```

The scheduler applies the commands after every stage, in the order they were recorded.
Commands can be recorded from several threads at once, so systems running in parallel can
use them.

## Resources

A resource is the only object of its type in the world: a service, settings or state that is
not attached to an entity.

```cpp
struct Score
{
    int points = 0;
};

world.insert_resource(Score{});
world.resource<Score>().points += 10;                     // must exist
if (auto* audio = world.try_resource<ember::platform::Audio>())
{
    // only if there is an audio device
}
```

Engine services are resources: `platform::Input`, `platform::Graphics`, `assets::AssetManager`,
`core::Time`, `core::EventBus`. Their plugins insert them, and systems find them by type. The
world destroys resources in reverse order of insertion, so a service is destroyed before the
services it was built on.

## The component registry

The `ecs::ComponentRegistry` resource knows component types by name. Scene files and the debug
inspector use it to read, write, show and edit components without knowing their types at compile
time. The engine components are registered from the start; a game registers its own types
before it loads a scene that uses them:

```cpp
world.resource<ember::ecs::ComponentRegistry>().register_component<Health>();
```

Registration needs no code per type: C++26 static reflection finds the name and the fields of
the struct at compile time. See [Scenes](../guides/scenes.md).

:::{seealso}
Every type and function used here is described on the API page {doc}`ember.ecs </api/ecs>`.
:::
