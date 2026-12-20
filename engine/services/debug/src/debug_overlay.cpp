module;

// raygui has no module and is a single header. CMake defines RAYGUI_IMPLEMENTATION for this file
// only, so the implementation is compiled here.
#include <raygui.h>

module ember.debug;

import ember.core;
import ember.ecs;
import std;

namespace ember::debug
{

namespace
{

constexpr float margin = 10.0f;
constexpr float row_height = 20.0f;
constexpr float panel_header_height = 28.0f;
constexpr float side_panel_width = 280.0f;
// Wider than the statistics, because field values such as colors are long
constexpr float inspector_panel_width = 400.0f;
constexpr float stats_panel_min_rows = 2.0f;
constexpr float log_panel_height = 220.0f;
constexpr float input_height = 28.0f;
constexpr std::size_t console_input_size = 256;
constexpr float milliseconds_per_second = 1000.0f;

// Values of raygui's default style that the UI scale multiplies. The text size is the height of
// the built-in font, so integer scales keep the font sharp.
constexpr float gui_text_size = 10.0f;
constexpr float gui_text_spacing = 1.0f;
constexpr float gui_text_box_padding = 4.0f;
constexpr float gui_scroll_bar_width = 12.0f;
constexpr float gui_scroll_speed = 12.0f;

std::string_view level_name(core::LogLevel level)
{
    switch (level)
    {
        case core::LogLevel::Trace:
            return "trace";
        case core::LogLevel::Debug:
            return "debug";
        case core::LogLevel::Info:
            return "info";
        case core::LogLevel::Warning:
            return "warning";
        case core::LogLevel::Error:
            return "error";
    }
    return "";
}

int scaled_style(float value, float scale)
{
    return std::max(1, static_cast<int>(std::lround(value * scale)));
}

} // namespace

struct DebugOverlay::State
{
    std::size_t max_log_lines = 0;
    float ui_scale = 1.0f;
    bool is_visible = false;
    bool is_console_focused = false;
    std::array<char, console_input_size> console_input{};
    ecs::Entity selected{};
    // How far the fields of the selected entity are scrolled; raygui changes it.
    ::Vector2 inspector_scroll{};
    std::map<std::string, std::string, std::less<>> stats{};
    // Log messages arrive from any thread; the rest is used only by the main thread.
    mutable std::mutex log_mutex{};
    std::deque<LogLine> log{};
    std::optional<core::LogSinkId> sink{};

    void add_log_line(core::LogLevel level, std::string_view message)
    {
        const std::scoped_lock lock{log_mutex};
        log.push_back({level, std::string{message}});
        if (log.size() > max_log_lines)
        {
            log.pop_front();
        }
    }

    float scaled(float length) const
    {
        return length * ui_scale;
    }

    ::Rectangle row(::Rectangle panel, float index) const
    {
        return {panel.x + scaled(margin),
                panel.y + scaled(panel_header_height) + index * scaled(row_height),
                panel.width - 2.0f * scaled(margin), scaled(row_height)};
    }

    void apply_gui_style() const
    {
        GuiSetStyle(DEFAULT, TEXT_SIZE, scaled_style(gui_text_size, ui_scale));
        GuiSetStyle(DEFAULT, TEXT_SPACING, scaled_style(gui_text_spacing, ui_scale));
        GuiSetStyle(TEXTBOX, TEXT_PADDING, scaled_style(gui_text_box_padding, ui_scale));
        GuiSetStyle(LISTVIEW, SCROLLBAR_WIDTH, scaled_style(gui_scroll_bar_width, ui_scale));
        GuiSetStyle(SCROLLBAR, SCROLL_SPEED, scaled_style(gui_scroll_speed, ui_scale));
    }

    void draw_stats(core::Seconds frame_time, float screen_height) const
    {
        const float rows = stats_panel_min_rows + static_cast<float>(stats.size());
        const ::Rectangle panel{
            scaled(margin), scaled(margin), scaled(side_panel_width),
            std::min(scaled(panel_header_height) + rows * scaled(row_height), screen_height)};
        GuiPanel(panel, "Statistics");

        const float seconds = frame_time.count();
        GuiLabel(row(panel, 0.0f),
                 std::format("frame: {:.2f} ms", seconds * milliseconds_per_second).c_str());
        GuiLabel(row(panel, 1.0f),
                 std::format("fps: {:.0f}", seconds > 0.0f ? 1.0f / seconds : 0.0f).c_str());
        float index = stats_panel_min_rows;
        for (const auto& [name, value] : stats)
        {
            GuiLabel(row(panel, index), std::format("{}: {}", name, value).c_str());
            index += 1.0f;
        }
    }

    void draw_inspector(std::span<const EntitySummary> entities, float screen_width, float height)
    {
        const ::Rectangle panel{screen_width - scaled(inspector_panel_width) - scaled(margin),
                                scaled(margin), scaled(inspector_panel_width), height};
        GuiPanel(panel, "Inspector");

        // The list takes at most half of the rows, so there is room for the selected entity
        const float list_rows = std::min(
            static_cast<float>(entities.size()),
            std::floor((height - scaled(panel_header_height)) / scaled(row_height) / 2.0f));
        const EntitySummary* shown = nullptr;
        float index = 0.0f;
        for (const EntitySummary& summary : entities)
        {
            if (summary.entity == selected)
            {
                shown = &summary;
            }
            if (index >= list_rows)
            {
                continue;
            }
            const std::string label =
                summary.name.empty() ? std::format("#{}", summary.entity.index) : summary.name;
            if (GuiButton(row(panel, index), label.c_str()) != 0 && selected != summary.entity)
            {
                selected = summary.entity;
                inspector_scroll = {};
            }
            index += 1.0f;
        }
        if (shown != nullptr)
        {
            const float top = panel.y + scaled(panel_header_height) +
                              list_rows * scaled(row_height) + scaled(margin);
            draw_fields(*shown, {panel.x + scaled(margin), top, panel.width - 2.0f * scaled(margin),
                                 panel.y + panel.height - top - scaled(margin)});
        }
    }

    // Draws the components of an entity with their fields in a scrollable area, because a
    // single entity can have more fields than fit into the panel.
    void draw_fields(const EntitySummary& summary, ::Rectangle bounds)
    {
        std::vector<std::string> lines{};
        for (const ComponentSummary& component : summary.components)
        {
            lines.emplace_back(component.name);
            for (const ecs::ComponentField& field : component.fields)
            {
                lines.push_back(std::format("  {}: {}", field.name, field.value));
            }
        }

        // As wide as the area inside the border and the vertical scroll bar, so that only the
        // vertical scroll bar appears
        const auto inner_width = bounds.width -
                                 2.0f * static_cast<float>(GuiGetStyle(DEFAULT, BORDER_WIDTH)) -
                                 static_cast<float>(GuiGetStyle(LISTVIEW, SCROLLBAR_WIDTH));
        const ::Rectangle content{0.0f, 0.0f, inner_width,
                                  static_cast<float>(lines.size()) * scaled(row_height)};
        ::Rectangle view{};
        GuiScrollPanel(bounds, nullptr, content, &inspector_scroll, &view);

        BeginScissorMode(static_cast<int>(view.x), static_cast<int>(view.y),
                         static_cast<int>(view.width), static_cast<int>(view.height));
        float index = 0.0f;
        for (const std::string& line : lines)
        {
            GuiLabel({view.x + scaled(margin),
                      view.y + inspector_scroll.y + index * scaled(row_height),
                      view.width - scaled(margin), scaled(row_height)},
                     line.c_str());
            index += 1.0f;
        }
        EndScissorMode();
    }

    std::optional<std::string> draw_log(float screen_width, float screen_height)
    {
        const ::Rectangle panel{scaled(margin),
                                screen_height - scaled(log_panel_height) - scaled(margin),
                                screen_width - 2.0f * scaled(margin), scaled(log_panel_height)};
        GuiPanel(panel, "Log");

        const float rows =
            (log_panel_height - panel_header_height - input_height - margin) / row_height;
        {
            const std::scoped_lock lock{log_mutex};
            const auto shown = std::min(log.size(), static_cast<std::size_t>(rows));
            float index = 0.0f;
            for (const LogLine& line : log | std::views::drop(log.size() - shown))
            {
                GuiLabel(row(panel, index),
                         std::format("[{}] {}", level_name(line.level), line.message).c_str());
                index += 1.0f;
            }
        }

        const ::Rectangle input{panel.x + scaled(margin),
                                panel.y + panel.height - scaled(input_height) - scaled(margin),
                                panel.width - 2.0f * scaled(margin), scaled(input_height)};
        std::optional<std::string> confirmed{};
        // raygui reports a click on the box, a click elsewhere while typing, and Enter the same
        // way, so Enter is told apart to keep typing after a command.
        if (GuiTextBox(input, console_input.data(), static_cast<int>(console_input.size()),
                       is_console_focused) != 0)
        {
            if (is_console_focused && IsKeyPressed(KEY_ENTER))
            {
                confirmed = std::string{console_input.data()};
                console_input.fill('\0');
            }
            else
            {
                is_console_focused = !is_console_focused;
            }
        }
        return confirmed;
    }
};

DebugOverlay::DebugOverlay(std::size_t max_log_lines) : m_state{std::make_unique<State>()}
{
    m_state->max_log_lines = max_log_lines;
    m_state->sink =
        core::add_log_sink([state = m_state.get()](core::LogLevel level, std::string_view message)
                           { state->add_log_line(level, message); });
}

DebugOverlay::~DebugOverlay()
{
    if (m_state != nullptr && m_state->sink)
    {
        core::remove_log_sink(*m_state->sink);
    }
}

DebugOverlay::DebugOverlay(DebugOverlay&& other) noexcept = default;

DebugOverlay& DebugOverlay::operator=(DebugOverlay&& other) noexcept
{
    if (this != &other)
    {
        if (m_state != nullptr && m_state->sink)
        {
            core::remove_log_sink(*m_state->sink);
        }
        m_state = std::move(other.m_state);
    }
    return *this;
}

bool DebugOverlay::is_visible() const
{
    return m_state->is_visible;
}

void DebugOverlay::set_visible(bool is_visible)
{
    m_state->is_visible = is_visible;
    if (!is_visible)
    {
        m_state->is_console_focused = false;
    }
}

void DebugOverlay::set_stat(std::string_view name, std::string value)
{
    m_state->stats.insert_or_assign(std::string{name}, std::move(value));
}

void DebugOverlay::remove_stat(std::string_view name)
{
    if (const auto found = m_state->stats.find(name); found != m_state->stats.end())
    {
        m_state->stats.erase(found);
    }
}

std::vector<LogLine> DebugOverlay::log_lines() const
{
    const std::scoped_lock lock{m_state->log_mutex};
    return {m_state->log.begin(), m_state->log.end()};
}

ecs::Entity DebugOverlay::selected_entity() const
{
    return m_state->selected;
}

void DebugOverlay::select(ecs::Entity entity)
{
    m_state->selected = entity;
}

float DebugOverlay::ui_scale() const
{
    return m_state->ui_scale;
}

void DebugOverlay::set_ui_scale(float scale)
{
    if (scale > 0.0f)
    {
        m_state->ui_scale = scale;
    }
}

bool DebugOverlay::is_console_focused() const
{
    return m_state->is_console_focused;
}

std::optional<std::string> DebugOverlay::draw(core::Seconds frame_time,
                                              std::span<const EntitySummary> entities)
{
    if (!m_state->is_visible)
    {
        return std::nullopt;
    }
    const auto screen_width = static_cast<float>(GetScreenWidth());
    const auto screen_height = static_cast<float>(GetScreenHeight());
    m_state->apply_gui_style();
    m_state->draw_stats(frame_time, screen_height);
    m_state->draw_inspector(entities, screen_width,
                            screen_height - m_state->scaled(log_panel_height + 3.0f * margin));
    return m_state->draw_log(screen_width, screen_height);
}

} // namespace ember::debug
