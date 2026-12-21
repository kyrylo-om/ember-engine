// Development tools: the debug window, the console and the entity inspector.
export module ember.debug;

export import :collider_outlines;
export import :console;
export import :debug_overlay;
export import :inspector;

import ember.core;
import ember.platform;
import std;

export namespace ember::debug
{

/// Settings of the debug plugin.
struct DebugSettings
{
    /// Key that shows and hides the overlay. It works while the game window has the focus.
    platform::Key toggle_key = platform::Key::Grave;
    /// Whether the overlay is shown from the start.
    bool is_visible = false;
    /// Whether console commands are also read from the terminal the game runs in.
    bool is_terminal_enabled = true;
    /// Number of log messages kept by the overlay.
    std::size_t max_log_lines = 200;
    /// Whether the outlines of all colliders are drawn while the overlay is shown.
    bool are_colliders_outlined = true;
    /// Factor that the text and controls of the overlay are scaled by, on top of the scale of
    /// the monitor.
    float ui_scale = 1.0f;
};

/// Adds the debug overlay, the console and the inspector.
///
/// `build()` inserts the resources `Console` and `DebugOverlay`, starts reading the terminal
/// if enabled, and adds these console commands:
/// - `help`: lists the commands;
/// - `quit`: asks the application to exit;
/// - `entities`: lists the entities with a name;
/// - `inspect <name>`: selects an entity by name and lists its components with the values
///   of their fields;
/// - `log_level <trace|debug|info|warning|error>`: sets the lowest level of written logs;
/// - `ui_scale [factor]`: shows or sets the scale of the overlay.
///
/// Its systems:
/// - `Stage::PreUpdate`: show or hide the overlay with `DebugSettings::toggle_key` and run
///   the queued console commands;
/// - `Stage::Render`: draw the overlay, and before it the outlines of the colliders while they
///   are enabled; then change the components as the user has edited them in the inspector.
///
/// The plugin must be added after the platform plugin, and after all plugins that draw in
/// `Stage::Render`, so that the overlay is drawn on top.
/// @note Meant for development: a game adds it only to its debug build.
struct DebugPlugin
{
    /// Settings of the overlay and the console.
    DebugSettings settings{};

    /// Inserts the resources, adds the commands and the systems.
    /// @param app Application to add the resources and systems to.
    void build(core::Application& app) const;
};

} // namespace ember::debug
