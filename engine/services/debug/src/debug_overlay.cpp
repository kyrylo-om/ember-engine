module;

// These libraries have no modules, or their modules do not export what the overlay needs.
#include <GLFW/glfw3.h>
#include <GLFW/glfw3native.h>
#include <X11/Xatom.h>
#include <imgui.h>
#include <imgui_impl_glfw.h>
#include <imgui_impl_opengl3.h>
// Building the default arrangement of docked panels is not part of the public API of ImGui.
#include <imgui_internal.h>
#include <rlgl.h>

module ember.debug;

import ember.common;
import ember.core;
import ember.ecs;
import std;

namespace ember::debug
{

namespace
{

constexpr const char* window_title = "Ember debug";
constexpr const char* entities_title = "Entities";
constexpr const char* inspector_title = "Inspector";
constexpr const char* stats_title = "Statistics";
constexpr const char* log_title = "Log";

// The GLSL version of OpenGL 3.3, which Raylib uses.
constexpr const char* glsl_version = "#version 330";

// Sizes at the scale 1.
constexpr ImVec2 window_size{760.0f, 560.0f};
constexpr float window_gap = 16.0f;
constexpr float frame_rate_margin = 8.0f;
constexpr float font_size = 15.0f;
constexpr float plot_height = 48.0f;

// Shares of the window that the panels take at first.
constexpr float log_share = 0.35f;
constexpr float left_share = 0.36f;
constexpr float stats_share = 0.45f;

constexpr float frame_rate_opacity = 0.6f;
constexpr std::size_t console_input_size = 256;
// Points of the plot of frame times, one per refresh: 8 seconds.
constexpr std::size_t frame_history_size = 120;
constexpr float milliseconds_per_second = 1000.0f;

// Values that change every frame cannot be read, so they are shown only 15 times a second.
constexpr core::Seconds refresh_period{1.0f / 15.0f};
// Numbers are aligned to the right in this many characters, enough for "-99999.99".
constexpr std::size_t number_width = 9;
// Single numbers are as wide as a part with a name of one letter, to line up with x.
constexpr std::size_t single_number_width = number_width + 2;
// Empty characters between the parts of a value, such as x and y.
constexpr std::size_t part_gap = 2;
constexpr std::size_t indent_width = 2;

// Dragging changes a number by this share of it per pixel, so that both a scale of 1 and a
// position of 1000 are easy to set, but at least by the lowest speed, to get away from zero.
constexpr double relative_drag_speed = 0.005;
constexpr double lowest_drag_speed = 0.01;
constexpr double lowest_integer_drag_speed = 0.1;
// Characters that can be typed into a text in addition to those it has.
constexpr std::size_t spare_text_size = 256;
constexpr float largest_channel = 255.0f;
// Values are packed as tightly as plain text, unlike other controls.
constexpr ImVec2 value_padding{4.0f, 1.0f};

constexpr ImVec4 background_color{0.09f, 0.09f, 0.11f, 1.0f};
constexpr ImVec4 bar_color{0.06f, 0.06f, 0.08f, 1.0f};
constexpr ImVec4 control_color{0.16f, 0.16f, 0.20f, 1.0f};
constexpr ImVec4 border_color{0.22f, 0.22f, 0.27f, 1.0f};
constexpr ImVec4 text_color{0.90f, 0.90f, 0.92f, 1.0f};
constexpr ImVec4 muted_color{0.56f, 0.56f, 0.62f, 1.0f};
constexpr ImVec4 accent_color{1.00f, 0.54f, 0.24f, 1.0f};
constexpr ImVec4 hovered_color{0.42f, 0.26f, 0.17f, 1.0f};
constexpr ImVec4 selected_color{0.54f, 0.30f, 0.16f, 1.0f};
constexpr ImVec4 warning_color{0.98f, 0.80f, 0.35f, 1.0f};
constexpr ImVec4 error_color{1.00f, 0.42f, 0.42f, 1.0f};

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

ImVec4 level_color(core::LogLevel level)
{
    switch (level)
    {
        case core::LogLevel::Trace:
        case core::LogLevel::Debug:
            return muted_color;
        case core::LogLevel::Info:
            return text_color;
        case core::LogLevel::Warning:
            return warning_color;
        case core::LogLevel::Error:
            return error_color;
    }
    return text_color;
}

void show_text(std::string_view text)
{
    ImGui::TextUnformatted(text.data(), text.data() + text.size());
}

// Starts a table of names and values. ImGui::EndTable() must follow if it returns true.
bool begin_value_table(const char* id)
{
    return ImGui::BeginTable(id, 2, ImGuiTableFlags_RowBg | ImGuiTableFlags_Resizable);
}

void show_muted_text(std::string_view text)
{
    ImGui::PushStyleColor(ImGuiCol_Text, muted_color);
    show_text(text);
    ImGui::PopStyleColor();
}

// Starts a row of a value table, shows the name and goes to the column of the value.
void begin_value_row(std::string_view name)
{
    ImGui::TableNextRow();
    ImGui::TableNextColumn();
    show_muted_text(name);
    ImGui::TableNextColumn();
}

void show_value_row(std::string_view name, std::string_view value)
{
    begin_value_row(name);
    // Wraps at the edge of the column
    ImGui::PushTextWrapPos(0.0f);
    show_text(value);
    ImGui::PopTextWrapPos();
}

// Returns the printf format that ImGui writes a number with, with the decimals of format_value().
std::string number_format(const ecs::ComponentField& field)
{
    const std::string text = format_value({.number = field.number});
    const std::size_t dot = text.find('.');
    const bool is_short = text.contains('e') || dot == std::string::npos;
    const std::string digits = is_short ? "%.3g" : std::format("%.{}f", text.size() - dot - 1);
    return digits + field.unit;
}

// Shows a field that can be edited, over the given width, and changes it with the user.
// Returns the new value in the frame it changes.
std::optional<Json> edit_value(ecs::ComponentField& field, float width)
{
    ImGui::SetNextItemWidth(width);
    switch (field.kind)
    {
        case ecs::FieldKind::Number:
        {
            double number = *field.number;
            const double speed =
                std::max(std::abs(number) * relative_drag_speed, lowest_drag_speed);
            if (ImGui::DragScalar("##value", ImGuiDataType_Double, &number,
                                  static_cast<float>(speed), nullptr, nullptr,
                                  number_format(field).c_str(), ImGuiSliderFlags_NoRoundToFormat) &&
                std::isfinite(number))
            {
                field.number = number;
                return Json{number};
            }
            return std::nullopt;
        }
        case ecs::FieldKind::Integer:
        {
            std::int64_t number = 0;
            std::from_chars(field.value.data(), field.value.data() + field.value.size(), number);
            const double speed =
                std::max(std::abs(static_cast<double>(number)) * relative_drag_speed,
                         lowest_integer_drag_speed);
            if (ImGui::DragScalar("##value", ImGuiDataType_S64, &number, static_cast<float>(speed),
                                  &field.minimum, &field.maximum, nullptr,
                                  ImGuiSliderFlags_AlwaysClamp))
            {
                field.value = std::format("{}", number);
                return Json{static_cast<double>(number)};
            }
            return std::nullopt;
        }
        case ecs::FieldKind::Boolean:
        {
            bool is_set = field.value == "true";
            // An empty box has almost the color of every second row
            ImGui::PushStyleVar(ImGuiStyleVar_FrameBorderSize, 1.0f);
            const bool is_clicked = ImGui::Checkbox("##value", &is_set);
            ImGui::PopStyleVar();
            if (is_clicked)
            {
                field.value = is_set ? "true" : "false";
                return Json{is_set};
            }
            return std::nullopt;
        }
        case ecs::FieldKind::Choice:
        {
            std::optional<Json> chosen{};
            if (ImGui::BeginCombo("##value", field.value.c_str()))
            {
                for (const std::string_view choice : field.choices)
                {
                    if (ImGui::Selectable(std::string{choice}.c_str(), choice == field.value))
                    {
                        field.value = choice;
                        chosen = Json{choice};
                    }
                }
                ImGui::EndCombo();
            }
            return chosen;
        }
        case ecs::FieldKind::Text:
        {
            std::vector<char> text(field.value.size() + spare_text_size);
            std::ranges::copy(field.value, text.begin());
            // Only a finished text is used: half of a name may be the name of nothing
            if (ImGui::InputText("##value", text.data(), text.size(),
                                 ImGuiInputTextFlags_EnterReturnsTrue))
            {
                field.value = text.data();
                return Json{field.value};
            }
            return std::nullopt;
        }
        case ecs::FieldKind::Color:
        {
            std::array<float, 4> channels{};
            for (const auto& [channel, part] : std::views::zip(channels, field.parts))
            {
                int number = 0;
                std::from_chars(part.value.data(), part.value.data() + part.value.size(), number);
                channel = static_cast<float>(number) / largest_channel;
            }
            if (ImGui::ColorEdit4("##value", channels.data(), ImGuiColorEditFlags_AlphaBar))
            {
                Json::Object color{};
                for (const auto& [channel, part] : std::views::zip(channels, field.parts))
                {
                    const float number =
                        std::round(std::clamp(channel, 0.0f, 1.0f) * largest_channel);
                    part.value = std::format("{:.0f}", number);
                    color.emplace_back(std::string{part.name}, Json{static_cast<double>(number)});
                }
                return Json{std::move(color)};
            }
            return std::nullopt;
        }
        case ecs::FieldKind::ReadOnly:
            break;
    }
    return std::nullopt;
}

// Shows the fields of one component and collects the changes the user makes.
class FieldEditor
{
public:
    FieldEditor(ecs::Entity entity, std::string_view component, std::vector<FieldEdit>& edits)
        : m_entity{entity}, m_component{component}, m_edits{edits}
    {
    }

    // Shows a field in a value table. Parts that have parts themselves get rows of their own.
    void show(ecs::ComponentField& field, const std::string& path, std::size_t depth)
    {
        const std::string name = std::string(depth * indent_width, ' ') + std::string{field.name};
        const float character_width = ImGui::CalcTextSize("0").x;
        if (field.kind == ecs::FieldKind::Number || field.kind == ecs::FieldKind::Integer)
        {
            begin_value_row(name);
            edit(field, path, character_width * static_cast<float>(single_number_width));
        }
        else if (field.kind != ecs::FieldKind::ReadOnly)
        {
            begin_value_row(name);
            // Up to the right edge of the column
            edit(field, path, -std::numeric_limits<float>::min());
        }
        else if (field.parts.empty())
        {
            show_value_row(name, field.value);
        }
        else if (std::ranges::all_of(field.parts, &std::vector<ecs::ComponentField>::empty,
                                     &ecs::ComponentField::parts))
        {
            begin_value_row(name);
            show_parts(field.parts, path);
        }
        else
        {
            begin_value_row(name);
            for (ecs::ComponentField& part : field.parts)
            {
                show(part, path_of(part, path), depth + 1);
            }
        }
    }

private:
    static std::string path_of(const ecs::ComponentField& part, const std::string& path)
    {
        return std::format("{}.{}", path, part.name);
    }

    void edit(ecs::ComponentField& field, const std::string& path, float width)
    {
        // The entity is a part of the ID, so that a value being dragged does not go on changing
        // when another entity is selected
        ImGui::PushID(static_cast<int>(m_entity.index));
        ImGui::PushID(path.c_str());
        if (std::optional<Json> value = edit_value(field, width))
        {
            m_edits.push_back({.entity = m_entity,
                               .component = std::string{m_component},
                               .path = path,
                               .value = std::move(*value)});
        }
        ImGui::PopID();
        ImGui::PopID();
    }

    // Shows the parts of a value side by side in columns of the same width, as many as fit into a
    // line, so that a part does not move when another one gets longer.
    void show_parts(std::vector<ecs::ComponentField>& parts, const std::string& path)
    {
        std::size_t name_width = 0;
        for (const ecs::ComponentField& part : parts)
        {
            name_width = std::max(name_width, part.name.size());
        }
        const float character_width = ImGui::CalcTextSize("0").x;
        const float column_width =
            character_width * static_cast<float>(name_width + 1 + number_width + part_gap);
        const float left = ImGui::GetCursorPosX();
        const auto columns = static_cast<std::size_t>(std::max(
            1.0f,
            (ImGui::GetContentRegionAvail().x + character_width * static_cast<float>(part_gap)) /
                column_width));
        for (std::size_t index = 0; index < parts.size(); ++index)
        {
            if (const std::size_t column = index % columns; column != 0)
            {
                ImGui::SameLine();
                ImGui::SetCursorPosX(left + static_cast<float>(column) * column_width);
            }
            ecs::ComponentField& part = parts[index];
            show_muted_text(std::format("{:<{}} ", part.name, name_width));
            ImGui::SameLine(0.0f, 0.0f);
            if (part.kind == ecs::FieldKind::ReadOnly)
            {
                show_text(std::format("{:>{}}", format_value(part), number_width));
            }
            else
            {
                edit(part, path_of(part, path), character_width * static_cast<float>(number_width));
            }
        }
    }

    ecs::Entity m_entity{};
    std::string_view m_component{};
    std::vector<FieldEdit>& m_edits;
};

std::string format_frame_rate(core::Seconds frame_time)
{
    const float seconds = frame_time.count();
    return std::format("{:.0f}", seconds > 0.0f ? 1.0f / seconds : 0.0f);
}

ImGuiStyle make_style(float scale)
{
    ImGuiStyle style{};
    ImGui::StyleColorsDark(&style);
    style.WindowPadding = {10.0f, 8.0f};
    style.FramePadding = {8.0f, 4.0f};
    style.CellPadding = {6.0f, 3.0f};
    style.FrameRounding = 4.0f;
    style.GrabRounding = 4.0f;
    style.ScrollbarRounding = 4.0f;
    style.TabRounding = 4.0f;
    // Windows of the operating system have square, opaque corners
    style.WindowRounding = 0.0f;
    style.WindowBorderSize = 0.0f;

    const auto set_color = [&style](ImGuiCol index, const ImVec4& color)
    {
        style.Colors[index] = color;
    };
    set_color(ImGuiCol_Text, text_color);
    set_color(ImGuiCol_TextDisabled, muted_color);
    set_color(ImGuiCol_WindowBg, background_color);
    set_color(ImGuiCol_PopupBg, bar_color);
    set_color(ImGuiCol_MenuBarBg, bar_color);
    set_color(ImGuiCol_TitleBg, bar_color);
    set_color(ImGuiCol_TitleBgActive, bar_color);
    set_color(ImGuiCol_Border, border_color);
    set_color(ImGuiCol_Separator, border_color);
    set_color(ImGuiCol_SeparatorHovered, accent_color);
    set_color(ImGuiCol_SeparatorActive, accent_color);
    set_color(ImGuiCol_FrameBg, control_color);
    set_color(ImGuiCol_FrameBgHovered, hovered_color);
    set_color(ImGuiCol_FrameBgActive, selected_color);
    set_color(ImGuiCol_CheckMark, accent_color);
    set_color(ImGuiCol_Header, control_color);
    set_color(ImGuiCol_HeaderHovered, hovered_color);
    set_color(ImGuiCol_HeaderActive, selected_color);
    set_color(ImGuiCol_Button, control_color);
    set_color(ImGuiCol_ButtonHovered, hovered_color);
    set_color(ImGuiCol_ButtonActive, selected_color);
    set_color(ImGuiCol_Tab, bar_color);
    set_color(ImGuiCol_TabHovered, hovered_color);
    set_color(ImGuiCol_TabSelected, background_color);
    set_color(ImGuiCol_TabSelectedOverline, accent_color);
    set_color(ImGuiCol_TabDimmed, bar_color);
    set_color(ImGuiCol_TabDimmedSelected, background_color);
    set_color(ImGuiCol_PlotLines, accent_color);
    set_color(ImGuiCol_DockingPreview, selected_color);

    style.ScaleAllSizes(scale);
    style.FontSizeBase = font_size;
    style.FontScaleMain = scale;
    return style;
}

// The ImGui context and its connection to the game window. It is destroyed before the window,
// because it owns resources of the OpenGL context.
class Gui
{
public:
    Gui() : m_game_window{glfwGetCurrentContext()}
    {
        ImGui::CreateContext();
        ImGuiIO& io = ImGui::GetIO();
        io.ConfigFlags |= ImGuiConfigFlags_DockingEnable | ImGuiConfigFlags_ViewportsEnable;
        // Windows outside the game window get a title bar from the operating system
        io.ConfigViewportsNoDecoration = false;
        // Otherwise ImGui writes the arrangement of the panels into the working directory
        io.IniFilename = nullptr;
        // A click on a number without dragging it starts typing
        io.ConfigDragClickToInputText = true;
        io.Fonts->AddFontDefaultVector();
        // ImGui calls the callbacks of Raylib after its own, so the input of the game still works
        constexpr bool are_callbacks_installed = true;
        ImGui_ImplGlfw_InitForOpenGL(m_game_window, are_callbacks_installed);
        ImGui_ImplOpenGL3_Init(glsl_version);

        ImGuiPlatformIO& platform = ImGui::GetPlatformIO();
        m_show_window = platform.Platform_ShowWindow;
        platform.Platform_ShowWindow = show_window_without_focus;
    }

    ~Gui()
    {
        ImGui_ImplOpenGL3_Shutdown();
        ImGui_ImplGlfw_Shutdown();
        ImGui::DestroyContext();
    }

    Gui(const Gui&) = delete;
    Gui& operator=(const Gui&) = delete;
    Gui(Gui&&) = delete;
    Gui& operator=(Gui&&) = delete;

    void begin_frame(float ui_scale)
    {
        const float scale = ui_scale * ImGui_ImplGlfw_GetContentScaleForWindow(m_game_window);
        if (scale != m_scale)
        {
            m_scale = scale;
            ImGui::GetStyle() = make_style(scale);
        }
        ImGui_ImplOpenGL3_NewFrame();
        ImGui_ImplGlfw_NewFrame();
        ImGui::NewFrame();
    }

    // Draws the frame. Windows outside the game window stay above it if are_always_on_top is set;
    // otherwise they only open above it, and the window that is clicked comes to the front.
    void end_frame(bool are_always_on_top)
    {
        ImGui::Render();
        // Raylib collects shapes and draws them later, so without this they would cover the GUI
        rlDrawRenderBatchActive();
        ImGui_ImplOpenGL3_RenderDrawData(ImGui::GetDrawData());
        ImGui::UpdatePlatformWindows();
        ImGui::RenderPlatformWindowsDefault();
        m_is_just_opened = m_is_just_opened && !is_window_chosen();
        keep_windows_above_game(are_always_on_top || m_is_just_opened);
        // Every window has its own OpenGL context, and Raylib expects the one of the game window
        glfwMakeContextCurrent(m_game_window);
    }

    float scaled(float length) const
    {
        return length * m_scale;
    }

private:
    // Window managers give the focus to every new window, which would take the keyboard from the
    // game. On X11 the user time 0 asks them not to, but then they may open the window behind the
    // game, so it is kept above the game until the user clicks one of them. GLFW has no settings
    // for this.
    static void show_window_without_focus(ImGuiViewport* viewport)
    {
        if (Display* display = glfwGetX11Display(); display != nullptr)
        {
            auto* window = static_cast<GLFWwindow*>(viewport->PlatformHandle);
            constexpr int bits_per_value = 32;
            // Xlib expects 32-bit properties as an array of long, passed as bytes
            const unsigned long user_time = 0;
            XChangeProperty(display, glfwGetX11Window(window),
                            XInternAtom(display, "_NET_WM_USER_TIME", False), XA_CARDINAL,
                            bits_per_value, PropModeReplace,
                            reinterpret_cast<const unsigned char*>(&user_time), 1);
            set_above_game(window, true);
            m_are_windows_above = true;
            m_is_just_opened = true;
        }
        m_show_window(viewport);
    }

    // Returns true if the user clicks the game window or has given the focus to another one.
    bool is_window_chosen() const
    {
        // ImGui also sees clicks that are shorter than a frame, unlike glfwGetMouseButton()
        if (ImGui::IsAnyMouseDown() &&
            ImGui::GetIO().MouseHoveredViewport == ImGui::GetMainViewport()->ID)
        {
            return true;
        }
        return std::ranges::any_of(
            ImGui::GetPlatformIO().Viewports,
            [this](const ImGuiViewport* viewport)
            {
                auto* window = static_cast<GLFWwindow*>(viewport->PlatformHandle);
                return window != nullptr && window != m_game_window &&
                       glfwGetWindowAttrib(window, GLFW_FOCUSED) == GLFW_TRUE;
            });
    }

    void keep_windows_above_game(bool are_above)
    {
        if (are_above == m_are_windows_above)
        {
            return;
        }
        m_are_windows_above = are_above;
        for (const ImGuiViewport* viewport : ImGui::GetPlatformIO().Viewports)
        {
            auto* window = static_cast<GLFWwindow*>(viewport->PlatformHandle);
            if (window != nullptr && window != m_game_window)
            {
                set_above_game(window, are_above);
            }
        }
    }

    // Window managers keep a window that belongs to another one, "transient" in X11, above it.
    static void set_above_game(GLFWwindow* window, bool is_above)
    {
        Display* display = glfwGetX11Display();
        if (display == nullptr)
        {
            return;
        }
        if (is_above)
        {
            auto* game_window = static_cast<GLFWwindow*>(ImGui::GetMainViewport()->PlatformHandle);
            XSetTransientForHint(display, glfwGetX11Window(window), glfwGetX11Window(game_window));
        }
        else
        {
            XDeleteProperty(display, glfwGetX11Window(window), XA_WM_TRANSIENT_FOR);
            // The window manager may put the window back to where it would be without the property,
            // which is behind the game, even if the user has just clicked it
            if (glfwGetWindowAttrib(window, GLFW_FOCUSED) == GLFW_TRUE)
            {
                XRaiseWindow(display, glfwGetX11Window(window));
                glfwFocusWindow(window);
            }
        }
    }

    // Static, because ImGui calls show_window_without_focus() without a pointer to the Gui.
    static inline bool m_are_windows_above = false;
    // True from opening a window until the user chooses which window to have in front. If a window
    // stopped belonging to the game before that, it would go behind the game.
    static inline bool m_is_just_opened = false;
    // The function of the GLFW backend that shows a window.
    static inline void (*m_show_window)(ImGuiViewport*) = nullptr;
    GLFWwindow* m_game_window = nullptr;
    float m_scale = 0.0f;
};

// Returns true while text is typed into a window of the overlay that has the focus. A text
// field stays active when the player goes back to the game window, but takes no keys then.
bool is_text_typed()
{
    const ImGuiWindow* window = ImGui::GetCurrentContext()->ActiveIdWindow;
    return ImGui::GetIO().WantTextInput && window != nullptr && window->Viewport != nullptr &&
           window->Viewport->PlatformWindowCreated &&
           ImGui::GetPlatformIO().Platform_GetWindowFocus(window->Viewport);
}

// Places the debug window to the right of the game window, or over its right side if there is
// no space left on the monitor.
void place_debug_window(const Gui& gui)
{
    const ImGuiViewport& game = *ImGui::GetMainViewport();
    const ImVec2 size{gui.scaled(window_size.x), gui.scaled(window_size.y)};
    ImVec2 position{game.Pos.x + game.Size.x + gui.scaled(window_gap), game.Pos.y};
    for (const ImGuiPlatformMonitor& monitor : ImGui::GetPlatformIO().Monitors)
    {
        const ImRect area{
            monitor.WorkPos,
            {monitor.WorkPos.x + monitor.WorkSize.x, monitor.WorkPos.y + monitor.WorkSize.y}};
        if (area.Contains(game.GetCenter()))
        {
            position.x = std::max(area.Min.x, std::min(position.x, area.Max.x - size.x));
        }
    }
    ImGui::SetNextWindowPos(position, ImGuiCond_FirstUseEver);
    ImGui::SetNextWindowSize(size, ImGuiCond_FirstUseEver);
}

void arrange_panels(ImGuiID dock_space)
{
    ImGui::DockBuilderRemoveNode(dock_space);
    ImGui::DockBuilderAddNode(dock_space, ImGuiDockNodeFlags_DockSpace);
    ImGui::DockBuilderSetNodeSize(dock_space, ImGui::GetContentRegionAvail());

    ImGuiID top = 0;
    const ImGuiID bottom =
        ImGui::DockBuilderSplitNode(dock_space, ImGuiDir_Down, log_share, nullptr, &top);
    ImGuiID right = 0;
    ImGuiID left = ImGui::DockBuilderSplitNode(top, ImGuiDir_Left, left_share, nullptr, &right);
    const ImGuiID left_bottom =
        ImGui::DockBuilderSplitNode(left, ImGuiDir_Down, stats_share, nullptr, &left);

    ImGui::DockBuilderDockWindow(entities_title, left);
    ImGui::DockBuilderDockWindow(stats_title, left_bottom);
    ImGui::DockBuilderDockWindow(inspector_title, right);
    ImGui::DockBuilderDockWindow(log_title, bottom);
    ImGui::DockBuilderFinish(dock_space);
}

} // namespace

struct DebugOverlay::State
{
    std::size_t max_log_lines = 0;
    float ui_scale = 1.0f;
    bool is_visible = false;
    bool is_console_focused = false;
    bool are_colliders_outlined = true;
    bool is_frame_rate_shown = true;
    bool is_always_on_top = false;
    bool are_values_frozen = false;
    std::array<char, console_input_size> console_input{};
    ImGuiTextFilter entity_filter{};
    ImGuiTextFilter log_filter{};
    ecs::Entity selected{};
    std::map<std::string, std::string, std::less<>> stats{};
    // The longest frame of every refresh in milliseconds, so that a single slow frame is not
    // lost between two points of the plot; the oldest one is at frame_history_start.
    std::array<float, frame_history_size> frame_history{};
    std::size_t frame_history_start = 0;
    // What the panels show. It is copied from the current values only once per refresh_period.
    ecs::Entity shown_entity{};
    std::optional<EntitySummary> shown_summary{};
    // Changes made in the inspector that are not applied yet.
    std::vector<FieldEdit> edits{};
    std::map<std::string, std::string, std::less<>> shown_stats{};
    core::Seconds shown_frame_time{};
    // Average since the last refresh, which the game window shows even if the values are frozen.
    core::Seconds average_frame_time{};
    // Time, number of frames and the longest frame since the last refresh.
    core::Seconds time_since_refresh{};
    std::size_t frames_since_refresh = 0;
    core::Seconds longest_since_refresh{};
    // Log messages arrive from any thread; the rest is used only by the main thread.
    mutable std::mutex log_mutex{};
    std::deque<LogLine> log{};
    std::optional<core::LogSinkId> sink{};
    // The area of the debug window that the panels are docked in; 0 until it is drawn.
    ImGuiID dock_space = 0;
    // Created when the overlay is shown for the first time, because it needs an open window.
    std::optional<Gui> gui{};

    void add_log_line(core::LogLevel level, std::string_view message)
    {
        const std::scoped_lock lock{log_mutex};
        log.push_back({level, std::string{message}});
        if (log.size() > max_log_lines)
        {
            log.pop_front();
        }
    }

    void show_entity(std::span<const EntitySummary> entities)
    {
        const auto found = std::ranges::find(entities, selected, &EntitySummary::entity);
        shown_entity = selected;
        shown_summary = found != entities.end() ? std::optional{*found} : std::nullopt;
    }

    // Updates what the panels show if it is time to.
    void refresh_values(core::Seconds frame_time, std::span<const EntitySummary> entities)
    {
        time_since_refresh += frame_time;
        ++frames_since_refresh;
        longest_since_refresh = std::max(longest_since_refresh, frame_time);
        const bool is_first = average_frame_time == core::Seconds::zero();
        if (is_first || time_since_refresh >= refresh_period)
        {
            frame_history[frame_history_start] =
                longest_since_refresh.count() * milliseconds_per_second;
            frame_history_start = (frame_history_start + 1) % frame_history.size();
            average_frame_time = time_since_refresh / static_cast<float>(frames_since_refresh);
            time_since_refresh = core::Seconds::zero();
            frames_since_refresh = 0;
            longest_since_refresh = core::Seconds::zero();
            if (is_first || !are_values_frozen)
            {
                shown_frame_time = average_frame_time;
                shown_stats = stats;
                show_entity(entities);
            }
        }
        // A newly selected entity does not wait, and is shown even if the values are frozen
        if (selected != shown_entity)
        {
            show_entity(entities);
        }
    }

    void draw_frame_rate() const
    {
        const ImGuiViewport& game = *ImGui::GetMainViewport();
        const float margin = gui->scaled(frame_rate_margin);
        // In the middle of the top edge, because games usually fill the corners themselves
        ImGui::SetNextWindowPos({game.GetCenter().x, game.Pos.y + margin}, ImGuiCond_Always,
                                {0.5f, 0.0f});
        ImGui::SetNextWindowViewport(game.ID);
        ImGui::SetNextWindowBgAlpha(frame_rate_opacity);
        constexpr ImGuiWindowFlags flags =
            ImGuiWindowFlags_NoDecoration | ImGuiWindowFlags_NoInputs | ImGuiWindowFlags_NoDocking |
            ImGuiWindowFlags_AlwaysAutoResize | ImGuiWindowFlags_NoFocusOnAppearing;
        if (ImGui::Begin("Frame rate", nullptr, flags))
        {
            show_text(format_frame_rate(average_frame_time) + " fps");
        }
        ImGui::End();
    }

    // Without this ImGui forgets the arrangement of the panels while the window is hidden.
    void keep_arrangement() const
    {
        if (dock_space != 0)
        {
            ImGui::DockSpace(dock_space, {}, ImGuiDockNodeFlags_KeepAliveOnly);
        }
    }

    // Draws the window that the panels are docked in, with its menu.
    void draw_window()
    {
        place_debug_window(*gui);
        ImGuiWindowClass window_class{};
        // Keeps it a separate window even where it overlaps the game window
        window_class.ViewportFlagsOverrideSet =
            ImGuiViewportFlags_NoAutoMerge | ImGuiViewportFlags_NoFocusOnAppearing;
        window_class.ViewportFlagsOverrideClear =
            ImGuiViewportFlags_NoDecoration | ImGuiViewportFlags_NoTaskBarIcon;
        ImGui::SetNextWindowClass(&window_class);

        constexpr ImGuiWindowFlags flags =
            ImGuiWindowFlags_MenuBar | ImGuiWindowFlags_NoTitleBar | ImGuiWindowFlags_NoCollapse |
            ImGuiWindowFlags_NoDocking | ImGuiWindowFlags_NoBringToFrontOnFocus |
            ImGuiWindowFlags_NoFocusOnAppearing;
        ImGui::PushStyleVar(ImGuiStyleVar_WindowPadding, {0.0f, 0.0f});
        const bool is_drawn = ImGui::Begin(window_title, &is_visible, flags);
        ImGui::PopStyleVar();

        dock_space = ImGui::GetID("panels");
        bool is_arrangement_reset = ImGui::DockBuilderGetNode(dock_space) == nullptr;
        if (is_drawn && ImGui::BeginMenuBar())
        {
            if (ImGui::BeginMenu("View"))
            {
                ImGui::MenuItem("Collider outlines", nullptr, &are_colliders_outlined);
                ImGui::MenuItem("Frame rate in the game", nullptr, &is_frame_rate_shown);
                ImGui::MenuItem("Always on top", nullptr, &is_always_on_top);
                ImGui::MenuItem("Freeze values", nullptr, &are_values_frozen);
                ImGui::Separator();
                is_arrangement_reset |= ImGui::MenuItem("Reset panels");
                ImGui::EndMenu();
            }
            if (are_values_frozen)
            {
                ImGui::TextColored(accent_color, "Values are frozen");
            }
            ImGui::EndMenuBar();
        }
        if (is_arrangement_reset)
        {
            arrange_panels(dock_space);
        }
        ImGui::DockSpace(dock_space);
        ImGui::End();
    }

    void draw_stats() const
    {
        if (ImGui::Begin(stats_title))
        {
            const float longest = std::ranges::max(frame_history);
            const std::string caption = std::format("longest frame {:.1f} ms", longest);
            ImGui::PlotLines("##frame times", frame_history.data(),
                             static_cast<int>(frame_history.size()),
                             static_cast<int>(frame_history_start), caption.c_str(), 0.0f, longest,
                             {ImGui::GetContentRegionAvail().x, gui->scaled(plot_height)});
            if (begin_value_table("stats"))
            {
                show_value_row("frame", std::format("{:.2f} ms", shown_frame_time.count() *
                                                                     milliseconds_per_second));
                show_value_row("fps", format_frame_rate(shown_frame_time));
                for (const auto& [name, value] : shown_stats)
                {
                    show_value_row(name, value);
                }
                ImGui::EndTable();
            }
        }
        ImGui::End();
    }

    void draw_entities(std::span<const EntitySummary> entities)
    {
        if (ImGui::Begin(entities_title))
        {
            draw_filter(entity_filter);
            if (ImGui::BeginChild("list"))
            {
                for (const EntitySummary& summary : entities)
                {
                    const std::string label = summary.name.empty()
                                                  ? std::format("#{}", summary.entity.index)
                                                  : summary.name;
                    if (!entity_filter.PassFilter(label.c_str()))
                    {
                        continue;
                    }
                    // Several entities can have the same name
                    ImGui::PushID(static_cast<int>(summary.entity.index));
                    // Selects when the button is pressed, not released: entities come and go, so
                    // the row can move away from the mouse in between
                    if (ImGui::Selectable(label.c_str(), summary.entity == selected,
                                          ImGuiSelectableFlags_SelectOnClick))
                    {
                        selected = summary.entity;
                    }
                    ImGui::PopID();
                }
            }
            ImGui::EndChild();
        }
        ImGui::End();
    }

    void draw_inspector()
    {
        if (ImGui::Begin(inspector_title))
        {
            if (!shown_summary)
            {
                ImGui::TextDisabled("%s", selected == ecs::null_entity
                                              ? "Select an entity to see its components"
                                              : "The selected entity does not exist any more");
            }
            else
            {
                show_text(shown_summary->name);
                ImGui::SameLine();
                ImGui::TextDisabled("#%u", static_cast<unsigned int>(shown_summary->entity.index));
                for (ComponentSummary& component : shown_summary->components)
                {
                    draw_component(component);
                }
            }
        }
        ImGui::End();
    }

    void draw_component(ComponentSummary& component)
    {
        const std::string name{component.name};
        if (ImGui::CollapsingHeader(name.c_str(), ImGuiTreeNodeFlags_DefaultOpen) &&
            begin_value_table(name.c_str()))
        {
            ImGui::PushStyleVar(ImGuiStyleVar_FramePadding,
                                {gui->scaled(value_padding.x), gui->scaled(value_padding.y)});
            FieldEditor editor{shown_summary->entity, component.name, edits};
            for (ecs::ComponentField& field : component.fields)
            {
                editor.show(field, std::string{field.name}, 0);
            }
            ImGui::PopStyleVar();
            ImGui::EndTable();
        }
    }

    std::optional<std::string> draw_log()
    {
        std::optional<std::string> confirmed{};
        if (ImGui::Begin(log_title))
        {
            draw_filter(log_filter);
            // Leaves a line for the input below
            if (ImGui::BeginChild("lines", {0.0f, -ImGui::GetFrameHeightWithSpacing()}))
            {
                draw_log_lines();
            }
            ImGui::EndChild();

            ImGui::SetNextItemWidth(-std::numeric_limits<float>::min());
            if (ImGui::InputTextWithHint("##command", "Command, for example: help",
                                         console_input.data(), console_input.size(),
                                         ImGuiInputTextFlags_EnterReturnsTrue))
            {
                if (console_input.front() != '\0')
                {
                    confirmed = std::string{console_input.data()};
                    console_input.fill('\0');
                }
                // Enter takes the focus from the field; give it back for the next command
                constexpr int previous_item = -1;
                ImGui::SetKeyboardFocusHere(previous_item);
            }
        }
        ImGui::End();
        return confirmed;
    }

    void draw_log_lines() const
    {
        ImGui::PushTextWrapPos(0.0f);
        {
            const std::scoped_lock lock{log_mutex};
            for (const LogLine& line : log)
            {
                const std::string text =
                    std::format("[{}] {}", level_name(line.level), line.message);
                if (log_filter.PassFilter(text.c_str()))
                {
                    ImGui::PushStyleColor(ImGuiCol_Text, level_color(line.level));
                    show_text(text);
                    ImGui::PopStyleColor();
                }
            }
        }
        ImGui::PopTextWrapPos();
        // Follows new messages unless the user has scrolled up
        if (ImGui::GetScrollY() >= ImGui::GetScrollMaxY())
        {
            ImGui::SetScrollHereY(1.0f);
        }
    }

    static void draw_filter(ImGuiTextFilter& filter)
    {
        ImGui::SetNextItemWidth(-std::numeric_limits<float>::min());
        if (ImGui::InputTextWithHint("##filter", "Filter", filter.InputBuf,
                                     std::size(filter.InputBuf)))
        {
            filter.Build();
        }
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

bool DebugOverlay::are_colliders_outlined() const
{
    return m_state->are_colliders_outlined;
}

void DebugOverlay::set_colliders_outlined(bool are_outlined)
{
    m_state->are_colliders_outlined = are_outlined;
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

std::vector<FieldEdit> DebugOverlay::take_edits()
{
    return std::exchange(m_state->edits, {});
}

std::optional<std::string> DebugOverlay::draw(core::Seconds frame_time,
                                              std::span<const EntitySummary> entities)
{
    if (!m_state->gui)
    {
        if (!m_state->is_visible)
        {
            return std::nullopt;
        }
        m_state->gui.emplace();
    }

    // Frames go on while the overlay is hidden: an empty frame closes the windows, and ImGui
    // keeps up with the input of the game window.
    m_state->gui->begin_frame(m_state->ui_scale);
    std::optional<std::string> confirmed{};
    if (m_state->is_visible)
    {
        m_state->draw_window();
        m_state->draw_entities(entities);
        // After the list, so that an entity selected in it is shown in the same frame
        m_state->refresh_values(frame_time, entities);
        if (m_state->is_frame_rate_shown)
        {
            m_state->draw_frame_rate();
        }
        m_state->draw_inspector();
        m_state->draw_stats();
        confirmed = m_state->draw_log();
    }
    else
    {
        m_state->keep_arrangement();
    }
    m_state->gui->end_frame(m_state->is_always_on_top);
    m_state->is_console_focused = m_state->is_visible && is_text_typed();
    return confirmed;
}

} // namespace ember::debug
