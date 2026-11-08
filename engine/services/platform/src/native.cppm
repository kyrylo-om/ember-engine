// Conversions between Ember and Raylib types, shared by the implementation units. This partition
// is not re-exported, so Raylib stays invisible to the users of the module.
module ember.platform:native;

import ember.common;
import raylib;
import std;

namespace ember::platform
{

/// Returns the object through which Raylib's window functions are called. There is one, because
/// Raylib has one window and the destructor of raylib::Window closes it.
raylib::Window& native_window();

inline raylib::Vector2 to_native(Vec2 vector)
{
    return raylib::Vector2{vector.x, vector.y};
}

inline raylib::Rectangle to_native(Rect rect)
{
    return raylib::Rectangle{rect.position.x, rect.position.y, rect.size.x, rect.size.y};
}

inline raylib::Color to_native(Color color)
{
    return raylib::Color{color.r, color.g, color.b, color.a};
}

/// Returns the data of a file in the form Raylib's loading functions take.
inline const unsigned char* to_native_bytes(std::span<const std::byte> data)
{
    // Both are views of the same raw bytes; Raylib only reads them.
    return reinterpret_cast<const unsigned char*>(data.data());
}

} // namespace ember::platform
