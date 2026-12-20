# Particles

The particle module simulates and draws particles for effects such as sparks, smoke and magic.
An emitter is a component, so any entity with a `Transform` can emit particles, and moving the
entity moves the emitter.

## Setup

```cpp
app.add_plugin(ember::render::RenderPlugin{});
app.add_plugin(ember::particles::ParticlePlugin{});  // after render, so particles are on top
```

The plugin simulates particles in `Stage::Update` and draws them in `Stage::Render`. Without the
platform plugin, particles are simulated but not drawn, which is how the tests run.

## Emitters

```cpp
const Entity torch = world.create();
world.add<Transform>(torch, {.position = {120.0f, 80.0f}});
world.add<Emitter>(torch, {.emission_rate = 80.0f,
                           .lifetime = std::chrono::duration<float>{0.8f},
                           .min_speed = 20.0f,
                           .max_speed = 60.0f,
                           .direction = -std::numbers::pi_v<float> / 2.0f,  // up
                           .spread = 0.4f,
                           .acceleration = {0.0f, -40.0f},
                           .start_color = {242, 89, 18, 255},
                           .end_color = {92, 62, 148, 0},
                           .start_size = 6.0f,
                           .end_size = 1.0f});
```

Every particle starts at the position of the entity with a random speed between `min_speed` and
`max_speed`, in a random direction at most `spread` radians from `direction`. Its color and
size change linearly from the start to the end values over its `lifetime`. Particles move in
world space: moving the emitter does not move the particles already emitted.

### Bursts

For one-time effects, emit a number of particles at once with `burst_count`; it is reset to 0
after the next update:

```cpp
Emitter& emitter = world.get<Emitter>(explosion);
emitter.is_emitting = false;   // no continuous emission
emitter.burst_count = 60;      // 60 particles in the next update
```

## Settings

| `particles::ParticleSettings`  | Default | Meaning                                                    |
|--------------------------------|---------|------------------------------------------------------------|
| `max_particles_per_emitter`    | 1024    | live particles per emitter; a full emitter emits no more   |
| `use_simd`                     | true    | simulate with `std::simd`; the scalar version is for tests and comparisons |
| `worker_threads`               | 1       | threads that simulate emitters in parallel; 0 is one per hardware thread |

Every emitter has its own pool of particles, and emitters share no data, so they can be
simulated in parallel. Handing the work to the threads costs about 0.2 ms per frame, so more
threads pay off only with many particles, around a million.

`particles::particle_count(world)` returns the number of live particles, for example for the
debug overlay.

## How it is fast

Particles are stored as structure of arrays: one array for every coordinate of the positions
and velocities and one for the ages, instead of one array of particle structs. A `std::simd`
register then holds the same value of several neighbouring particles, so one instruction moves
several particles. Dead particles are removed by moving the last live particle into their place,
so removing is constant time and the live particles stay packed at the front of the arrays.

:::{seealso}
Every type and function used here is described on the API page {doc}`ember.particles </api/particles>`.
:::
