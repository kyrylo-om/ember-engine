export module ember.debug:debug_overlay;

import :inspector;
import ember.core;
import ember.ecs;
import std;

export namespace ember::debug
{

/// Log message kept by the overlay.
struct LogLine
{
    /// Level the message was written with.
    core::LogLevel level = core::LogLevel::Info;
    /// Text of the message.
    std::string message{};
};

/// State of the debug overlay: whether it is shown, the statistics, the last log messages and
/// the entity selected in the inspector.
///
/// The overlay has two parts. The game window shows only the frame rate, so the game stays
/// visible. A separate window holds the panels: the entities, the inspector, the statistics
/// and the log with a console input line. Its panels can be rearranged or dragged out into
/// windows of their own. Closing the window hides the overlay. The debug plugin draws the
/// overlay in `Stage::Render`.
class DebugOverlay
{
public:
    /// Creates a hidden overlay and starts keeping log messages.
    /// @param max_log_lines Number of log messages kept; older ones are dropped.
    explicit DebugOverlay(std::size_t max_log_lines);

    /// Stops keeping log messages.
    ~DebugOverlay();

    DebugOverlay(const DebugOverlay&) = delete;
    DebugOverlay& operator=(const DebugOverlay&) = delete;

    /// Takes over the state; log messages keep arriving.
    DebugOverlay(DebugOverlay&& other) noexcept;

    /// Stops keeping log messages for this overlay, then takes over the state of `other`.
    DebugOverlay& operator=(DebugOverlay&& other) noexcept;

    /// Returns true while the overlay is shown.
    bool is_visible() const;

    /// Shows or hides the overlay.
    void set_visible(bool is_visible);

    /// Sets a line of the statistics panel, for example the number of particles. Values are
    /// kept until they are changed or removed, so they are usually set every frame.
    /// @param name Label of the line; a line with the same label is replaced.
    /// @param value Text shown next to the label.
    void set_stat(std::string_view name, std::string value);

    /// Removes a line of the statistics panel.
    /// @param name Label of the line. Nothing happens if there is no such line.
    void remove_stat(std::string_view name);

    /// Returns the kept log messages, the oldest first.
    /// @return Copy of the messages, because new ones can arrive from any thread.
    std::vector<LogLine> log_lines() const;

    /// Returns the entity shown in the inspector; the null entity if none is selected.
    ecs::Entity selected_entity() const;

    /// Selects the entity shown in the inspector.
    /// @param entity Entity to show; the null entity clears the selection.
    void select(ecs::Entity entity);

    /// Returns true if the outlines of the colliders are drawn while the overlay is shown.
    bool are_colliders_outlined() const;

    /// Turns the outlines of the colliders on or off.
    void set_colliders_outlined(bool are_outlined);

    /// Returns the factor that the text and controls of the overlay are scaled by.
    float ui_scale() const;

    /// Sets the factor that the text and controls of the overlay are scaled by, on top of the
    /// scale of the monitor.
    /// @param scale Factor greater than zero; other values are ignored.
    void set_ui_scale(float scale);

    /// Returns true while the console input line or a filter takes the typed text. Keys that
    /// control the game or show and hide the overlay must not act then.
    bool is_console_focused() const;

    /// Returns the changes the user has made in the inspector since the last call. The debug
    /// plugin applies them with `apply_edit()` after every `draw()`.
    [[nodiscard]] std::vector<FieldEdit> take_edits();

    /// Draws the overlay if it is visible and closes its windows if it is not. The debug plugin
    /// calls it in `Stage::Render` every frame.
    /// @param frame_time Length of the current frame.
    /// @param entities Entities listed by the inspector. Clicking one selects it.
    /// @return The line confirmed in the console input in this frame, if there is one.
    /// @note Needs an open window and a started frame.
    [[nodiscard]] std::optional<std::string> draw(core::Seconds frame_time,
                                                  std::span<const EntitySummary> entities);

private:
    // The log sink refers to this state, so it needs a stable address while the overlay
    // itself is moved into the world.
    struct State;
    std::unique_ptr<State> m_state;
};

} // namespace ember::debug
