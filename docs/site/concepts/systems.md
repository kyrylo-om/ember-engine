# Systems and scheduling

A system is a function that runs over the world once every time its stage runs:

```cpp
using System = std::move_only_function<void(ember::ecs::World& world)>;
```

Free functions, lambdas and lambdas that own state all work:

```cpp
app.add_system(Stage::Update, "spin", spin);
app.add_system(Stage::Update, "count_frames",
               [frames = 0](World&) mutable { ++frames; });
```

The name appears in logs: if a system throws an exception, the scheduler logs it with the
name of the system and passes the exception on.

## Order

Systems of a stage run in the order they were added. After all systems of a stage have run,
the commands they recorded are applied, so the next stage sees their changes. Choose the stage
by what a system needs:

- read input in `PreUpdate` or early in `Update`;
- move bodies by physics in `FixedUpdate`, or let the physics plugin do it;
- write game logic in `Update`;
- follow the player with the camera and queue shapes in `PostUpdate`, after everything moved;
- draw in `Render`, where systems draw in the order they were added.

## Running systems in parallel

By default, every system runs on the main thread, one after another. With worker threads,
systems that say which components and resources they use can run at the same time:

```cpp
ember::core::Application app{{.worker_threads = 0}};  // one thread per hardware thread

app.add_system(Stage::Update, "move_spirits", move_spirits,
               Access{}.reads<Time, Spirit>().writes<Transform>());
app.add_system(Stage::Update, "age_particles", age_particles,
               Access{}.reads<Time>().writes<Lifetime>());
app.add_system(Stage::Update, "update_score", update_score);  // no access: runs alone
```

`core::Access` lists the types a system **reads** and **writes**. Two systems conflict when
one of them writes a type that the other reads or writes. Reading the same type is no
conflict.

### Batches

The scheduler groups neighbouring systems of a stage into batches, keeping their order:

```mermaid
flowchart LR
    subgraph b1 ["Batch 1: in parallel"]
        direction TB
        A["<b>A</b><br>reads Time<br>writes Transform"]
        B["<b>B</b><br>reads Time<br>writes Lifetime"]
    end
    subgraph b2 ["Batch 2"]
        C["<b>C</b><br>reads Transform,<br>which A writes"]
    end
    subgraph b3 ["Batch 3: alone"]
        D["<b>D</b><br>no access declared"]
    end
    subgraph b4 ["Batch 4"]
        E["<b>E</b><br>reads Time<br>writes Score"]
    end
    b1 --> b2 --> b3 --> b4
```

The systems were added in the order A, B, C, D, E.

Going through the systems in order, a system joins the current batch if it declares its access
and conflicts with no system in it. Otherwise it starts the next batch. So a system still runs
after every system added before it that it conflicts with, and the program does the same as
on one thread, only faster. A system without declared access always runs alone.

The batches are computed when systems are added, so running them needs no allocation.

### What to declare

- Every component type the system views, and every resource it uses: `const` ones as reads,
  others as writes.
- Commands and the event bus are not declared: both can be used from parallel systems.

:::{warning}
Systems that use the window, graphics or audio must not declare access. Those services work
only on the main thread, and a system without access always runs there.
:::

### How many threads

`ApplicationConfig::worker_threads` sets the number of threads: 1 (the default) runs every
system on the main thread, 0 uses one per hardware thread. The threads belong to a
`core::ThreadPool` built on `std::execution` (the stdexec library, until GCC ships it), which
splits work over a fixed number of threads. Running a batch in parallel pays off when its
systems do more work than it takes to hand it to the threads, so measure before turning it on;
the thread count stays as configured and does not adapt to the load.

## Events

Systems talk to each other through events on the `core::EventBus` resource. Any copyable type
can be an event:

```cpp
struct CoinCollected
{
    Entity coin;
    int value;
};

// in one system
world.resource<EventBus>().publish(CoinCollected{coin, 10});

// in another system, in the next frame
for (const CoinCollected& event : world.resource<EventBus>().read<CoinCollected>())
{
    world.resource<Score>().points += event.value;
}
```

Events are buffered per frame. An event published during a frame can be read during the whole
next frame, by every system, in the order it was published; after that it is dropped. So the
order of systems does not decide whether an event is seen, and every reader sees the same
events.

Engine modules publish events too: physics publishes `physics::CollisionStarted` and
`physics::TriggerEntered`, and the platform plugin publishes `core::ExitRequested` when the
window is closed.

:::{note}
Systems in `FixedUpdate` run zero or several times per frame, so they can see the events of a
frame zero or several times.
:::

:::{seealso}
Every type and function used here is described on the API page {doc}`ember.core </api/core>`.
:::
