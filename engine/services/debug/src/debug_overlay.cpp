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
constexpr float stats_panel_min_rows = 2.0f;
constexpr float log_panel_height = 220.0f;
constexpr float input_height = 28.0f;
constexpr std::size_t console_input_size = 256;
constexpr float milliseconds_per_second = 1000.0f;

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

::Rectangle row(::Rectangle panel, float index)
{
    return {panel.x + margin, panel.y + panel_header_height + index * row_height,
            panel.width - 2.0f * margin, row_height};
}

} // namespace

struct DebugOverlay::State
{
    std::size_t max_log_lines = 0;
    bool is_visible = false;
    bool is_console_focused = false;
    std::array<char, console_input_size> console_input{};
    ecs::Entity selected{};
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

    void draw_stats(core::Seconds frame_time, float screen_height) const
    {
        const float rows = stats_panel_min_rows + static_cast<float>(stats.size());
        const ::Rectangle panel{margin, margin, side_panel_width,
                                std::min(panel_header_height + rows * row_height, screen_height)};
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
        const ::Rectangle panel{screen_width - side_panel_width - margin, margin, side_panel_width,
                                height};
        GuiPanel(panel, "Inspector");

        float index = 0.0f;
        const float max_rows = (height - panel_header_height) / row_height;
        for (const EntitySummary& summary : entities)
        {
            if (index >= max_rows)
            {
                return;
            }
            const std::string label =
                summary.name.empty() ? std::format("#{}", summary.entity.index) : summary.name;
            if (GuiButton(row(panel, index), label.c_str()) != 0)
            {
                selected = summary.entity;
            }
            index += 1.0f;

            if (summary.entity != selected)
            {
                continue;
            }
            for (const std::string_view component : summary.components)
            {
                if (index >= max_rows)
                {
                    return;
                }
                GuiLabel(row(panel, index), std::format("  {}", component).c_str());
                index += 1.0f;
            }
        }
    }

    std::optional<std::string> draw_log(float screen_width, float screen_height)
    {
        const ::Rectangle panel{margin, screen_height - log_panel_height - margin,
                                screen_width - 2.0f * margin, log_panel_height};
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

        const ::Rectangle input{panel.x + margin, panel.y + panel.height - input_height - margin,
                                panel.width - 2.0f * margin, input_height};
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
    m_state->draw_stats(frame_time, screen_height);
    m_state->draw_inspector(entities, screen_width, screen_height - log_panel_height - 3 * margin);
    return m_state->draw_log(screen_width, screen_height);
}

} // namespace ember::debug
