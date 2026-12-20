# Examples

Programs built with Ember, in
[`examples/`](https://github.com/kyrylo-om/ember-engine/tree/main/examples). Each one is a
separate executable; build and run one with `run.sh`:

```console
$ ./docker.sh ./run.sh render_demo
```

::::{grid} 1 1 3 3
:gutter: 3

:::{grid-item-card} hello
:link: ../getting-started/first-game
:link-type: doc
The smallest complete game: a ball that the keys move. Explained line by line in the tutorial.

*Uses: platform · render · input*
:::

:::{grid-item-card} render_demo
:link: render-demo
:link-type: doc
A grid of spinning sprites, a camera, shapes under the mouse, flames from a sprite sheet with
tweens, and every asset feature: embedded files, files from disk, scenes, saving and JSON
settings.

*Uses: render · animation · assets · debug*
:::

:::{grid-item-card} yozakura
:link: yozakura
:link-type: doc
A small game on every module: a girl catches spirit flames under falling cherry petals.

*Uses: all modules*
:::
::::
