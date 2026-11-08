module ember.platform;

import raylib;
import std;

namespace ember::platform
{

namespace
{

struct KeyMapping
{
    Key key = Key::A;
    int native = 0;
};

using enum raylib::KeyboardKey;

constexpr std::array key_mappings{
    KeyMapping{Key::A, KEY_A},
    KeyMapping{Key::B, KEY_B},
    KeyMapping{Key::C, KEY_C},
    KeyMapping{Key::D, KEY_D},
    KeyMapping{Key::E, KEY_E},
    KeyMapping{Key::F, KEY_F},
    KeyMapping{Key::G, KEY_G},
    KeyMapping{Key::H, KEY_H},
    KeyMapping{Key::I, KEY_I},
    KeyMapping{Key::J, KEY_J},
    KeyMapping{Key::K, KEY_K},
    KeyMapping{Key::L, KEY_L},
    KeyMapping{Key::M, KEY_M},
    KeyMapping{Key::N, KEY_N},
    KeyMapping{Key::O, KEY_O},
    KeyMapping{Key::P, KEY_P},
    KeyMapping{Key::Q, KEY_Q},
    KeyMapping{Key::R, KEY_R},
    KeyMapping{Key::S, KEY_S},
    KeyMapping{Key::T, KEY_T},
    KeyMapping{Key::U, KEY_U},
    KeyMapping{Key::V, KEY_V},
    KeyMapping{Key::W, KEY_W},
    KeyMapping{Key::X, KEY_X},
    KeyMapping{Key::Y, KEY_Y},
    KeyMapping{Key::Z, KEY_Z},
    KeyMapping{Key::Digit0, KEY_ZERO},
    KeyMapping{Key::Digit1, KEY_ONE},
    KeyMapping{Key::Digit2, KEY_TWO},
    KeyMapping{Key::Digit3, KEY_THREE},
    KeyMapping{Key::Digit4, KEY_FOUR},
    KeyMapping{Key::Digit5, KEY_FIVE},
    KeyMapping{Key::Digit6, KEY_SIX},
    KeyMapping{Key::Digit7, KEY_SEVEN},
    KeyMapping{Key::Digit8, KEY_EIGHT},
    KeyMapping{Key::Digit9, KEY_NINE},
    KeyMapping{Key::F1, KEY_F1},
    KeyMapping{Key::F2, KEY_F2},
    KeyMapping{Key::F3, KEY_F3},
    KeyMapping{Key::F4, KEY_F4},
    KeyMapping{Key::F5, KEY_F5},
    KeyMapping{Key::F6, KEY_F6},
    KeyMapping{Key::F7, KEY_F7},
    KeyMapping{Key::F8, KEY_F8},
    KeyMapping{Key::F9, KEY_F9},
    KeyMapping{Key::F10, KEY_F10},
    KeyMapping{Key::F11, KEY_F11},
    KeyMapping{Key::F12, KEY_F12},
    KeyMapping{Key::Space, KEY_SPACE},
    KeyMapping{Key::Enter, KEY_ENTER},
    KeyMapping{Key::Escape, KEY_ESCAPE},
    KeyMapping{Key::Backspace, KEY_BACKSPACE},
    KeyMapping{Key::Tab, KEY_TAB},
    KeyMapping{Key::Delete, KEY_DELETE},
    KeyMapping{Key::Insert, KEY_INSERT},
    KeyMapping{Key::Home, KEY_HOME},
    KeyMapping{Key::End, KEY_END},
    KeyMapping{Key::PageUp, KEY_PAGE_UP},
    KeyMapping{Key::PageDown, KEY_PAGE_DOWN},
    KeyMapping{Key::Left, KEY_LEFT},
    KeyMapping{Key::Right, KEY_RIGHT},
    KeyMapping{Key::Up, KEY_UP},
    KeyMapping{Key::Down, KEY_DOWN},
    KeyMapping{Key::LeftShift, KEY_LEFT_SHIFT},
    KeyMapping{Key::RightShift, KEY_RIGHT_SHIFT},
    KeyMapping{Key::LeftControl, KEY_LEFT_CONTROL},
    KeyMapping{Key::RightControl, KEY_RIGHT_CONTROL},
    KeyMapping{Key::LeftAlt, KEY_LEFT_ALT},
    KeyMapping{Key::RightAlt, KEY_RIGHT_ALT},
    KeyMapping{Key::Grave, KEY_GRAVE},
    KeyMapping{Key::Minus, KEY_MINUS},
    KeyMapping{Key::Equal, KEY_EQUAL},
    KeyMapping{Key::LeftBracket, KEY_LEFT_BRACKET},
    KeyMapping{Key::RightBracket, KEY_RIGHT_BRACKET},
    KeyMapping{Key::Backslash, KEY_BACKSLASH},
    KeyMapping{Key::Semicolon, KEY_SEMICOLON},
    KeyMapping{Key::Apostrophe, KEY_APOSTROPHE},
    KeyMapping{Key::Comma, KEY_COMMA},
    KeyMapping{Key::Period, KEY_PERIOD},
    KeyMapping{Key::Slash, KEY_SLASH},
};
static_assert(key_mappings.size() == key_count, "every Key needs a mapping");

constexpr std::uint32_t max_one_byte_codepoint = 0x7F;
constexpr std::uint32_t max_two_byte_codepoint = 0x7FF;
constexpr std::uint32_t max_three_byte_codepoint = 0xFFFF;
constexpr std::uint32_t continuation_marker = 0x80;
constexpr std::uint32_t continuation_mask = 0x3F;
constexpr int continuation_bits = 6;
constexpr std::uint32_t two_byte_marker = 0xC0;
constexpr std::uint32_t three_byte_marker = 0xE0;
constexpr std::uint32_t four_byte_marker = 0xF0;

std::string encode_utf8(std::uint32_t codepoint)
{
    const auto byte = [](std::uint32_t value)
    {
        return static_cast<char>(value);
    };
    const auto continuation = [&byte](std::uint32_t value, int shift)
    {
        return byte(continuation_marker | ((value >> shift) & continuation_mask));
    };

    std::string encoded{};
    if (codepoint <= max_one_byte_codepoint)
    {
        encoded += byte(codepoint);
    }
    else if (codepoint <= max_two_byte_codepoint)
    {
        encoded += byte(two_byte_marker | (codepoint >> continuation_bits));
        encoded += continuation(codepoint, 0);
    }
    else if (codepoint <= max_three_byte_codepoint)
    {
        encoded += byte(three_byte_marker | (codepoint >> (2 * continuation_bits)));
        encoded += continuation(codepoint, continuation_bits);
        encoded += continuation(codepoint, 0);
    }
    else
    {
        encoded += byte(four_byte_marker | (codepoint >> (3 * continuation_bits)));
        encoded += continuation(codepoint, 2 * continuation_bits);
        encoded += continuation(codepoint, continuation_bits);
        encoded += continuation(codepoint, 0);
    }
    return encoded;
}

} // namespace

void poll_input(Input& input)
{
    input.begin_frame();

    for (const KeyMapping& mapping : key_mappings)
    {
        input.set_key_down(mapping.key, raylib::Keyboard::IsKeyDown(mapping.native));
    }

    using enum raylib::MouseButton;
    input.set_mouse_down(MouseButton::Left, raylib::Mouse::IsButtonDown(MOUSE_BUTTON_LEFT));
    input.set_mouse_down(MouseButton::Right, raylib::Mouse::IsButtonDown(MOUSE_BUTTON_RIGHT));
    input.set_mouse_down(MouseButton::Middle, raylib::Mouse::IsButtonDown(MOUSE_BUTTON_MIDDLE));

    const auto position = raylib::Mouse::GetPosition();
    input.set_mouse_position({position.x, position.y});
    input.add_mouse_wheel(raylib::Mouse::GetWheelMove());

    // Raylib queues the typed characters and returns 0 when the queue is empty.
    while (const int codepoint = raylib::Keyboard::GetCharPressed())
    {
        input.add_text(encode_utf8(static_cast<std::uint32_t>(codepoint)));
    }
}

} // namespace ember::platform
