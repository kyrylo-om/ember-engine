# debug

Development tools: the debug window (Dear ImGui), the terminal console and the entity
inspector. Games add the plugin only to their debug builds.

The game window shows only the frame rate and the collider outlines. Everything else is in a
separate window with dockable panels, so it does not cover the game.

The overlay is the one exception to the rule that only `platform` uses Raylib: Raylib, its
GLFW and Dear ImGui are used in the sources, never in the interfaces.
