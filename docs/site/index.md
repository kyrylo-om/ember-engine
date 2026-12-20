---
hide-toc: true
---

# Ember

::::{container} ember-hero
<img class="ember-hero-flame" src="_static/logo.svg" alt="" aria-hidden="true">

A minimalistic 2D game framework in modern C++26. A game is an ordinary C++ program: it
creates an application, adds plugins and its own systems, and runs.

:::{container} ember-actions
```{button-ref} getting-started/install
:ref-type: doc
:color: primary
Get started
```
```{button-ref} getting-started/first-game
:ref-type: doc
:color: primary
:outline:
Your first game
```
```{button-ref} api/index
:ref-type: doc
:color: primary
:outline:
API reference
```
```{button-link} https://github.com/kyrylo-om/ember-engine
:color: primary
:outline:
GitHub
```
:::
::::

This is a complete game, a ball that the keys move around the window. The
[tutorial](getting-started/first-game.md) explains it line by line.

```{literalinclude} ../../examples/hello/main.cpp
:caption: examples/hello/main.cpp
:language: cpp
:start-at: int main()
```

## What is inside

::::{grid} 1 2 2 3
:gutter: 3

:::{grid-item-card} {octicon}`stack;1.1em;ember-card-icon` Entities and components
:link: concepts/ecs
:link-type: doc
Plain structs as components, views with structured bindings, resources for services and
deferred commands.
:::

:::{grid-item-card} {octicon}`workflow;1.1em;ember-card-icon` Parallel systems
:link: concepts/systems
:link-type: doc
Systems that declare what they read and write run in parallel on a thread pool built on
`std::execution`.
:::

:::{grid-item-card} {octicon}`image;1.1em;ember-card-icon` Rendering
:link: guides/rendering
:link-type: doc
Sprites and shapes in layers, a camera that moves, rotates and zooms, and culling of
everything off screen.
:::

:::{grid-item-card} {octicon}`zap;1.1em;ember-card-icon` Physics
:link: guides/physics
:link-type: doc
Rigid bodies with box and circle colliders, collision and trigger events and ray casts,
simulated by Box2D.
:::

:::{grid-item-card} {octicon}`sparkle-fill;1.1em;ember-card-icon` Particles
:link: guides/particles
:link-type: doc
Emitters as components, simulated with `std::simd` and, for very many particles, on
several threads.
:::

:::{grid-item-card} {octicon}`package;1.1em;ember-card-icon` Assets and scenes
:link: guides/assets
:link-type: doc
Files embedded with `#embed` or read from disk, and scenes saved as JSON through C++26
static reflection.
:::

:::{grid-item-card} {octicon}`tools;1.1em;ember-card-icon` Debug tools
:link: guides/debug
:link-type: doc
A window with the entities, an inspector, statistics, the log and a console, built with
Dear ImGui.
:::

:::{grid-item-card} {octicon}`code;1.1em;ember-card-icon` C++26 throughout
:link: concepts/modern-cpp
:link-type: doc
Modules, `import std`, contracts, reflection, `#embed`, `std::simd` and `std::execution`.
:::

:::{grid-item-card} {octicon}`play;1.1em;ember-card-icon` Examples
:link: examples/index
:link-type: doc
A small game on every module and demos of single features, each explained step by step.
:::
::::

## Where to go next

- **New to Ember?** Build it with [Installation](getting-started/install.md), then write
  [your first game](getting-started/first-game.md).
- **Want to understand how it works?** Start with [the architecture](concepts/architecture.md)
  and [the application](concepts/application.md).
- **Looking for a function?** Press <kbd>Ctrl</kbd> <kbd>K</kbd> to search, or open the
  [API reference](api/index.md) of a module.

```{toctree}
:hidden:
:caption: Getting started

getting-started/install
getting-started/first-game
```

```{toctree}
:hidden:
:caption: Concepts

concepts/architecture
concepts/application
concepts/ecs
concepts/systems
concepts/modern-cpp
```

```{toctree}
:hidden:
:caption: Guides

guides/platform
guides/rendering
guides/physics
guides/particles
guides/assets
guides/scenes
guides/json
guides/debug
```

```{toctree}
:hidden:
:caption: Examples

examples/index
examples/render-demo
examples/yozakura
```

```{toctree}
:hidden:
:caption: Reference

api/index
contributing
```
