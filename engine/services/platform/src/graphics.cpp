module ember.platform;

import :native;
import raylib;
import std;

namespace ember::platform
{

namespace
{

constexpr float degrees_per_radian = 180.0f / std::numbers::pi_v<float>;
constexpr int circle_outline_segments = 64;
// Raylib's built-in font is only readable with a gap between the letters that grows with the
// text. Loaded fonts have the gaps in their glyphs.
constexpr float builtin_font_spacing = 0.1f;

Vec2 rotated(Vec2 vector, float angle)
{
    const float sine = std::sin(angle);
    const float cosine = std::cos(angle);
    return {vector.x * cosine - vector.y * sine, vector.x * sine + vector.y * cosine};
}

} // namespace

struct Graphics::Resources
{
    ResourceTable<Texture, raylib::Texture> textures{};
    ResourceTable<Font, raylib::Font> fonts{};

    void set_font(raylib::Text& text, float size, Handle<Font> font) const
    {
        if (const raylib::Font* loaded = fonts.find(font))
        {
            text.SetFont(*loaded);
        }
        else
        {
            text.SetSpacing(size * builtin_font_spacing);
        }
    }
};

Graphics::Graphics() : m_resources{std::make_unique<Resources>()}
{
}

Graphics::~Graphics() = default;
Graphics::Graphics(Graphics&& other) noexcept = default;
Graphics& Graphics::operator=(Graphics&& other) noexcept = default;

std::expected<Handle<Texture>, PlatformError> Graphics::create_texture(const Image& image)
{
    const auto pixel_count =
        static_cast<std::size_t>(image.width) * static_cast<std::size_t>(image.height);
    if (image.width <= 0 || image.height <= 0 || image.pixels.size() != pixel_count)
    {
        return std::unexpected{PlatformError::InvalidData};
    }
    try
    {
        // Raylib's generated images are 8-bit RGBA, the layout of Color, so the pixels can be
        // copied into one as they are.
        raylib::Image native{raylib::Image::Color(image.width, image.height)};
        std::ranges::copy(std::as_bytes(std::span{image.pixels}),
                          static_cast<std::byte*>(native.data));
        return m_resources->textures.add(raylib::Texture{native});
    }
    catch (const raylib::RaylibException&)
    {
        return std::unexpected{PlatformError::InvalidData};
    }
}

std::expected<Handle<Texture>, PlatformError>
Graphics::load_texture(std::span<const std::byte> data, std::string_view format)
{
    return decode_image(data, format)
        .and_then([this](const Image& image) { return create_texture(image); });
}

void Graphics::unload_texture(Handle<Texture> texture)
{
    m_resources->textures.remove(texture);
}

std::optional<Vec2> Graphics::texture_size(Handle<Texture> texture) const
{
    const raylib::Texture* found = m_resources->textures.find(texture);
    if (found == nullptr)
    {
        return std::nullopt;
    }
    return Vec2{static_cast<float>(found->GetWidth()), static_cast<float>(found->GetHeight())};
}

std::expected<Handle<Font>, PlatformError> Graphics::load_font(std::span<const std::byte> data,
                                                               std::string_view format, int size)
{
    try
    {
        return m_resources->fonts.add(raylib::Font{std::string{format}, to_native_bytes(data),
                                                   static_cast<int>(data.size()), size, nullptr,
                                                   0});
    }
    catch (const raylib::RaylibException&)
    {
        return std::unexpected{PlatformError::InvalidData};
    }
}

void Graphics::unload_font(Handle<Font> font)
{
    m_resources->fonts.remove(font);
}

void Graphics::begin_frame(Color clear_color)
{
    native_window().BeginDrawing();
    native_window().ClearBackground(to_native(clear_color));
}

void Graphics::end_frame()
{
    native_window().EndDrawing();
}

void Graphics::begin_view(const View& view)
{
    raylib::Camera2D camera{to_native(view.offset), to_native(view.target),
                            view.rotation * degrees_per_radian, view.zoom};
    camera.BeginMode();
}

void Graphics::end_view()
{
    raylib::Camera2D{}.EndMode();
}

void Graphics::draw_texture(Handle<Texture> texture, const TextureDraw& draw)
{
    const raylib::Texture* found = m_resources->textures.find(texture);
    if (found == nullptr)
    {
        return;
    }
    const bool is_whole_texture = draw.source.size == Vec2{};
    const Vec2 source_size = is_whole_texture ? Vec2{static_cast<float>(found->GetWidth()),
                                                     static_cast<float>(found->GetHeight())}
                                              : draw.source.size;
    const Vec2 size{source_size.x * draw.scale.x, source_size.y * draw.scale.y};

    // Raylib mirrors the image when the size of the source rectangle is negative.
    const raylib::Rectangle source{draw.source.position.x, draw.source.position.y,
                                   draw.is_flipped_x ? -source_size.x : source_size.x,
                                   draw.is_flipped_y ? -source_size.y : source_size.y};
    const raylib::Rectangle destination{draw.position.x, draw.position.y, size.x, size.y};
    found->Draw(source, destination, to_native(size / 2.0f), draw.rotation * degrees_per_radian,
                to_native(draw.tint));
}

void Graphics::draw_rect(Rect rect, Color color)
{
    to_native(rect).Draw(to_native(color));
}

void Graphics::draw_rect_outline(Rect rect, float thickness, Color color)
{
    to_native(rect).DrawLines(to_native(color), thickness);
}

void Graphics::draw_circle(Vec2 center, float radius, Color color)
{
    to_native(center).DrawCircle(radius, to_native(color));
}

void Graphics::draw_circle_outline(Vec2 center, float radius, Color color)
{
    const float step = 2.0f * std::numbers::pi_v<float> / circle_outline_segments;
    Vec2 previous = center + Vec2{radius, 0.0f};
    for (int i = 1; i <= circle_outline_segments; ++i)
    {
        const Vec2 next = center + rotated({radius, 0.0f}, step * static_cast<float>(i));
        to_native(previous).DrawLine(to_native(next), to_native(color));
        previous = next;
    }
}

void Graphics::draw_line(Vec2 from, Vec2 to, float thickness, Color color)
{
    to_native(from).DrawLine(to_native(to), thickness, to_native(color));
}

void Graphics::draw_text(std::string_view text, Vec2 position, float size, Color color,
                         Handle<Font> font)
{
    raylib::Text native{std::string{text}, size, to_native(color)};
    m_resources->set_font(native, size, font);
    native.Draw(to_native(position));
}

Vec2 Graphics::measure_text(std::string_view text, float size, Handle<Font> font) const
{
    raylib::Text native{std::string{text}, size};
    m_resources->set_font(native, size, font);
    const auto measured = native.MeasureEx();
    return {measured.x, measured.y};
}

Vec2 screen_to_world(const View& view, Vec2 point)
{
    return view.target + rotated(point - view.offset, -view.rotation) / view.zoom;
}

Vec2 world_to_screen(const View& view, Vec2 point)
{
    return view.offset + rotated(point - view.target, view.rotation) * view.zoom;
}

} // namespace ember::platform
