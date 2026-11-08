module ember.platform;

import :native;
import raylib;
import std;

namespace ember::platform
{

namespace
{

raylib::Window g_native_window{};

unsigned int window_flags(const WindowSettings& settings)
{
    unsigned int flags = 0;
    if (settings.is_resizable)
    {
        flags |= static_cast<unsigned int>(raylib::ConfigFlags::FLAG_WINDOW_RESIZABLE);
    }
    if (settings.is_fullscreen)
    {
        flags |= static_cast<unsigned int>(raylib::ConfigFlags::FLAG_FULLSCREEN_MODE);
    }
    if (settings.is_vsync)
    {
        flags |= static_cast<unsigned int>(raylib::ConfigFlags::FLAG_VSYNC_HINT);
    }
    return flags;
}

} // namespace

raylib::Window& native_window()
{
    return g_native_window;
}

std::expected<Window, PlatformError> Window::open(const WindowSettings& settings)
{
    if (raylib::Window::IsReady())
    {
        return std::unexpected{PlatformError::WindowUnavailable};
    }
    try
    {
        // Engine problems are reported through return values and the log, so Raylib only writes
        // to the terminal when something is wrong.
        raylib::Window::Init(settings.width, settings.height, settings.title,
                             window_flags(settings), raylib::TraceLogLevel::LOG_WARNING);
    }
    catch (const raylib::RaylibException&)
    {
        return std::unexpected{PlatformError::WindowUnavailable};
    }
    // By default Raylib closes the window on Escape, but in a game that key belongs to the game.
    raylib::Window::SetExitKey(0);

    Window window{};
    window.m_is_open = true;
    return window;
}

Window::~Window()
{
    if (m_is_open)
    {
        raylib::Window::Close();
    }
}

Window::Window(Window&& other) noexcept : m_is_open{std::exchange(other.m_is_open, false)}
{
}

Window& Window::operator=(Window&& other) noexcept
{
    if (this != &other)
    {
        if (m_is_open)
        {
            raylib::Window::Close();
        }
        m_is_open = std::exchange(other.m_is_open, false);
    }
    return *this;
}

bool Window::should_close() const
{
    return raylib::Window::ShouldClose();
}

Vec2 Window::size() const
{
    return {static_cast<float>(raylib::Window::GetWidth()),
            static_cast<float>(raylib::Window::GetHeight())};
}

void Window::set_title(std::string_view title)
{
    native_window().SetTitle(std::string{title});
}

bool Window::is_fullscreen() const
{
    return raylib::Window::IsFullscreen();
}

void Window::set_fullscreen(bool is_fullscreen)
{
    if (is_fullscreen != raylib::Window::IsFullscreen())
    {
        native_window().ToggleFullscreen();
    }
}

} // namespace ember::platform
