module ember.platform;

import :native;
import raylib;
import std;

namespace ember::platform
{

std::expected<Image, PlatformError> decode_image(std::span<const std::byte> data,
                                                 std::string_view format)
{
    try
    {
        const raylib::Image decoded{std::string{format}, to_native_bytes(data),
                                    static_cast<int>(data.size())};
        const int width = decoded.GetWidth();
        const int height = decoded.GetHeight();

        // Files can store pixels in many layouts; this converts them to 8-bit RGBA.
        auto* colors = decoded.LoadColors();
        if (colors == nullptr)
        {
            return std::unexpected{PlatformError::InvalidData};
        }
        Image image{width, height, {}};
        image.pixels.reserve(static_cast<std::size_t>(width) * static_cast<std::size_t>(height));
        for (std::size_t i = 0; i < image.pixels.capacity(); ++i)
        {
            image.pixels.push_back({colors[i].r, colors[i].g, colors[i].b, colors[i].a});
        }
        decoded.UnloadColors(colors);
        return image;
    }
    catch (const raylib::RaylibException&)
    {
        return std::unexpected{PlatformError::InvalidData};
    }
}

} // namespace ember::platform
