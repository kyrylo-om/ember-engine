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

## What Ember is

Ember gives a game what most 2D games need: a window with input and audio, sprites and
shapes, animation, physics, particles, assets, scenes and debug tools. Each part is a C++
module, and a game links only the modules it uses. There is no editor and no scripting
language: the game is written in C++ against a small API, and the libraries underneath, Raylib
and Box2D, never appear in it.

The engine is written in C++26 throughout, with modules, `import std`, contracts, static
reflection, `#embed`, `std::simd` and `std::execution`. [C++26 in Ember](concepts/modern-cpp.md)
shows where each of them is used.

## How a game is built

::::{grid} 1 1 3 3
:gutter: 3

:::{grid-item-card} {octicon}`stack;1.1em;ember-card-icon` Components hold the data
:link: concepts/ecs
:link-type: doc
A game object is an entity, an ID with plain structs attached to it as components: a
position, a sprite, a rigid body. All of them live in one world.
:::

:::{grid-item-card} {octicon}`workflow;1.1em;ember-card-icon` Systems hold the logic
:link: concepts/systems
:link-type: doc
Systems are functions that run over the components every frame, in fixed stages. Systems
that declare what they read and write run in parallel.
:::

:::{grid-item-card} {octicon}`plug;1.1em;ember-card-icon` Plugins bring the engine
:link: concepts/application
:link-type: doc
Every engine module is a plugin that adds its resources and systems to the application.
A game adds the plugins it needs, then its own systems.
:::
::::

## Modules

::::{grid} 1 2 2 4
:gutter: 3

:::{grid-item-card} {octicon}`device-desktop;1.1em;ember-card-icon` Window, input and audio
:link: guides/platform
:link-type: doc
A window, keyboard and mouse input bound to named actions, drawing primitives, sounds and
music.
:::

:::{grid-item-card} {octicon}`image;1.1em;ember-card-icon` Rendering
:link: guides/rendering
:link-type: doc
Sprites and shapes in layers, a camera that moves, rotates and zooms, and culling of
everything off screen.
:::

:::{grid-item-card} {octicon}`play;1.1em;ember-card-icon` Animation
:link: guides/animation
:link-type: doc
Clips of frames from sprite sheets, and tweens that move, turn, scale and fade along easing
curves.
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

:::{grid-item-card} {octicon}`package;1.1em;ember-card-icon` Assets
:link: guides/assets
:link-type: doc
Files embedded with `#embed` or read from disk, loaded once and shared by name.
:::

:::{grid-item-card} {octicon}`file-code;1.1em;ember-card-icon` Scenes
:link: guides/scenes
:link-type: doc
Entities saved to JSON and loaded back through C++26 static reflection, with no code per
component.
:::

:::{grid-item-card} {octicon}`tools;1.1em;ember-card-icon` Debug tools
:link: guides/debug
:link-type: doc
A window with the entities, an inspector, statistics, the log and a console, built with
Dear ImGui.
:::
::::

## What a game looks like

The `main()` of the smallest example, a ball that the keys move around the window. It adds
two plugins and four systems of its own, then runs.
[Your first game](getting-started/first-game.md) builds the whole program line by line, and
[the examples](examples/index.md) show larger games.

```{literalinclude} ../../examples/hello/main.cpp
:caption: examples/hello/main.cpp
:language: cpp
:start-at: int main()
```

## Where to go next

- **New to Ember?** Build it with [Installation](getting-started/install.md), then write
  [your first game](getting-started/first-game.md).
- **Want to understand how it works?** Start with [the architecture](concepts/architecture.md)
  and [the application](concepts/application.md).
- **Looking for a function?** Press <kbd>Ctrl</kbd> + <kbd>K</kbd> to search, or open the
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
guides/animation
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
