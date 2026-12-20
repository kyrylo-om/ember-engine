# C++26 in Ember

Ember is written in C++26 and uses its new features where they make the engine simpler or
faster. Some of them are only in GCC 16 so far, which is why Ember needs it.

| Feature                    | Where it is used                                                 |
|----------------------------|------------------------------------------------------------------|
| Modules, `import std`      | every engine module and game                                     |
| Static reflection          | JSON conversion, scenes, the component registry and inspector    |
| Contracts                  | checks of the engine API in debug builds                         |
| `#embed`                   | asset files compiled into the executable                         |
| `std::simd`                | particle simulation                                              |
| `std::execution`           | the thread pool that runs systems and emitters in parallel       |
| `std::expected`            | every operation that can fail, instead of exceptions             |
| `std::move_only_function`, `std::function_ref` | systems, commands, console handlers, parallel work |

## Modules

Every engine module is a C++ module with a primary interface and partitions:

```cpp
// engine/ecs/ecs.cppm
export module ember.ecs;

export import :commands;
export import :world;
// ...
```

A game writes `import ember.ecs;` instead of including headers. Modules are compiled once and
imported as compiled interfaces, nothing leaks between them except what is exported, and
`import std;` brings the whole standard library in at the cost of one import. CMake 4.2 with
Ninja builds them; `CMAKE_CXX_MODULE_STD` enables `import std`.

## Static reflection

Reflection lets code look at types at compile time. Ember uses it to visit the fields of any
struct without code written per type:

```cpp
struct Settings
{
    float volume = 0.8f;
    bool is_fullscreen = false;
};

ember::Json json = ember::to_json(Settings{});   // {"volume": 0.8, "is_fullscreen": false}
auto settings = ember::from_json<Settings>(json);
```

`to_json` and `from_json` go over the members with `template for` and
`std::meta::nonstatic_data_members_of`, and name the members and enumerators with
`std::meta::identifier_of`. The same helpers let the component registry save components in
scenes and show their fields in the debug inspector. GCC enables reflection with
`-freflection`, which Ember sets for the whole build.

## Contracts

Functions of the engine API check their preconditions with contract assertions:

```cpp
template <typename T>
T& World::get(Entity entity)
{
    T* component = try_get<T>(entity);
    contract_assert(component != nullptr);
    return *component;
}
```

In debug builds a violated contract stops the program with the condition that failed. In
release builds the checks are ignored and cost nothing.

## `#embed`

`#embed` includes the bytes of a file as an initializer list, so assets become part of the
executable:

```cpp
constexpr unsigned char girl_png[] = {
#embed "assets/girl.png"
};
catalog.add("girl.png", std::as_bytes(std::span{girl_png}));
```

See [Assets](../guides/assets.md).

## `std::simd`

The particle system stores particles as separate arrays of positions, velocities and ages, one
per coordinate, and updates them with `std::simd`, several particles per instruction. A scalar version of the same code is
kept for tests and comparisons; `ParticleSettings::use_simd` chooses between them.

## `std::execution`

`core::ThreadPool` runs work on a fixed number of threads through senders and receivers from
`std::execution`. GCC 16 does not ship it yet, so Ember uses
[stdexec](https://github.com/NVIDIA/stdexec), the reference implementation, until it does. The
scheduler runs batches of systems on it, and the particle system can simulate emitters on it.
