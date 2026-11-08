// Tries out platform, render and debug in a window, with its own main loop instead of an
// application. Sprites use the ECS components as plain structs, without a world.
//
// Controls: WASD move, Q/E rotate, mouse wheel zoom, Space plays a sound, F flips the sprites,
// the key left of 1 shows the debug overlay, Escape quits.

import ember.common;
import ember.core;
import ember.debug;
import ember.ecs;
import ember.platform;
import ember.render;
import std;

namespace
{

using ember::Color;
using ember::Handle;
using ember::Rect;
using ember::Vec2;
using ember::core::Seconds;
using ember::platform::Key;

constexpr int checker_size = 32;
constexpr int checker_cell = 8;
constexpr int grid_size = 40;
constexpr float grid_spacing = 96.0f;
constexpr float camera_speed = 400.0f;
constexpr float rotation_speed = 1.0f;
constexpr float zoom_step = 1.1f;
constexpr float sprite_spin_speed = 0.5f;
constexpr int layer_count = 3;

constexpr Color sky{24, 28, 44, 255};
constexpr Color orange{240, 140, 60, 255};
constexpr Color teal{60, 200, 180, 255};
constexpr Color yellow{240, 220, 80, 255};

constexpr int sample_rate = 22050;
constexpr int beep_samples = sample_rate / 5;
constexpr float beep_frequency = 660.0f;
constexpr float beep_amplitude = 8000.0f;

ember::platform::Image make_checker_image()
{
    ember::platform::Image image{checker_size, checker_size, {}};
    for (int y = 0; y < checker_size; ++y)
    {
        for (int x = 0; x < checker_size; ++x)
        {
            const bool is_light = (x / checker_cell + y / checker_cell) % 2 == 0;
            image.pixels.push_back(is_light ? Color::white : Color{170, 170, 170, 255});
        }
    }
    return image;
}

// Builds a WAV file in memory, as an embedded asset would provide it.
std::vector<std::byte> make_beep_wav()
{
    std::vector<std::byte> file{};
    const auto append_text = [&file](std::string_view text)
    {
        for (const char character : text)
        {
            file.push_back(static_cast<std::byte>(character));
        }
    };
    const auto append_number = [&file](std::uint32_t value, int bytes)
    {
        for (int i = 0; i < bytes; ++i)
        {
            file.push_back(static_cast<std::byte>((value >> (8 * i)) & 0xFF));
        }
    };

    const auto data_size = static_cast<std::uint32_t>(beep_samples) * 2;
    const auto rate = static_cast<std::uint32_t>(sample_rate);
    append_text("RIFF");
    append_number(36 + data_size, 4);
    append_text("WAVEfmt ");
    append_number(16, 4);
    append_number(1, 2);
    append_number(1, 2);
    append_number(rate, 4);
    append_number(rate * 2, 4);
    append_number(2, 2);
    append_number(16, 2);
    append_text("data");
    append_number(data_size, 4);
    for (int i = 0; i < beep_samples; ++i)
    {
        const float time = static_cast<float>(i) / static_cast<float>(sample_rate);
        const float wave = std::sin(2.0f * std::numbers::pi_v<float> * beep_frequency * time);
        const auto sample = static_cast<std::int16_t>(wave * beep_amplitude);
        append_number(static_cast<std::uint16_t>(sample), 2);
    }
    return file;
}

struct DemoSprite
{
    ember::ecs::Transform transform{};
    ember::ecs::Sprite sprite{};
};

std::vector<DemoSprite> make_sprites(Handle<ember::Texture> texture)
{
    constexpr std::array tints{orange, teal, yellow};
    std::vector<DemoSprite> sprites{};
    for (int y = -grid_size / 2; y < grid_size / 2; ++y)
    {
        for (int x = -grid_size / 2; x < grid_size / 2; ++x)
        {
            const int kind = std::abs(x + y) % layer_count;
            DemoSprite demo{};
            demo.transform.position = {static_cast<float>(x) * grid_spacing,
                                       static_cast<float>(y) * grid_spacing};
            demo.transform.scale = {1.0f + static_cast<float>(kind),
                                    1.0f + static_cast<float>(kind)};
            demo.sprite.texture = texture;
            demo.sprite.tint = tints[static_cast<std::size_t>(kind)];
            demo.sprite.layer = kind;
            sprites.push_back(demo);
        }
    }
    return sprites;
}

void bind_actions(ember::platform::Input& input)
{
    input.bind("left", Key::A);
    input.bind("right", Key::D);
    input.bind("up", Key::W);
    input.bind("down", Key::S);
    input.bind("turn_left", Key::Q);
    input.bind("turn_right", Key::E);
    input.bind("beep", Key::Space);
    input.bind("flip", Key::F);
    input.bind("quit", Key::Escape);
}

void move_camera(ember::ecs::Camera& camera, const ember::platform::Input& input, float dt)
{
    camera.position += Vec2{input.axis("left", "right"), input.axis("up", "down")} * camera_speed *
                       dt / camera.zoom;
    camera.rotation += input.axis("turn_left", "turn_right") * rotation_speed * dt;
    camera.zoom *= std::pow(zoom_step, input.mouse_wheel());
}

} // namespace

int main()
{
    auto window =
        ember::platform::Window::open({.title = "Ember platform demo", .is_resizable = true});
    if (!window)
    {
        ember::core::log_error("the window cannot be opened");
        return 1;
    }
    ember::platform::Graphics graphics{};
    ember::platform::Input input{};
    bind_actions(input);
    ember::debug::DebugOverlay overlay{64};

    auto audio = ember::platform::Audio::open();
    const std::vector<std::byte> beep_file = make_beep_wav();
    Handle<ember::Sound> beep{};
    if (audio)
    {
        beep = audio->load_sound(beep_file, ".wav").value_or(Handle<ember::Sound>{});
    }
    else
    {
        ember::core::log_warning("no audio device, the demo runs without sound");
    }

    const auto texture = graphics.create_texture(make_checker_image());
    if (!texture)
    {
        ember::core::log_error("the texture cannot be created");
        return 1;
    }
    std::vector<DemoSprite> sprites = make_sprites(*texture);
    const std::vector<ember::debug::EntitySummary> inspected{
        {ember::ecs::Entity{1, 1}, "player", {"Transform", "Sprite", "Velocity"}},
        {ember::ecs::Entity{2, 1}, "camera", {"Camera"}},
    };

    ember::ecs::Camera camera{};
    ember::render::DrawList list{};
    bool is_flipped = false;
    auto previous_time = std::chrono::steady_clock::now();
    ember::core::log_info("demo started with {} sprites", sprites.size());

    while (!window->should_close() && !input.is_action_pressed("quit"))
    {
        const auto now = std::chrono::steady_clock::now();
        const Seconds frame_time = now - previous_time;
        previous_time = now;
        const float dt = frame_time.count();

        ember::platform::poll_input(input);
        if (audio)
        {
            audio->update();
        }
        if (!overlay.is_console_focused())
        {
            move_camera(camera, input, dt);
            if (input.is_action_pressed("beep") && audio)
            {
                audio->play_sound(beep);
            }
            if (input.is_action_pressed("flip"))
            {
                is_flipped = !is_flipped;
            }
            if (input.is_key_pressed(Key::Grave))
            {
                overlay.set_visible(!overlay.is_visible());
            }
        }

        const ember::platform::View view = ember::render::make_view(camera, window->size());
        const Rect area = ember::render::visible_area(view, window->size());

        list.clear();
        for (DemoSprite& demo : sprites)
        {
            demo.transform.rotation += sprite_spin_speed * dt;
            demo.sprite.is_flipped_x = is_flipped;
            const Vec2 image_size = *graphics.texture_size(demo.sprite.texture);
            if (ember::render::overlaps(ember::render::sprite_bounds(demo.transform, image_size),
                                        area))
            {
                list.add(ember::render::make_sprite_draw(demo.sprite, demo.transform),
                         demo.sprite.layer);
            }
        }
        const std::size_t drawn_sprites = list.items().size();

        const Vec2 mouse = ember::platform::screen_to_world(view, input.mouse_position());
        list.add(
            ember::render::Shape{ember::render::CircleShape{mouse, 24.0f, true}, Color::red, 10});
        list.add(ember::render::Shape{ember::render::LineShape{{}, mouse, 2.0f}, Color::green, 10});
        list.add(ember::render::Shape{
            ember::render::RectShape{{{-48.0f, -48.0f}, {96.0f, 96.0f}}, 3.0f}, Color::white, 10});
        list.sort();

        overlay.set_stat("sprites", std::format("{} of {}", drawn_sprites, sprites.size()));

        graphics.begin_frame(sky);
        graphics.begin_view(view);
        list.draw(graphics);
        graphics.end_view();
        graphics.draw_text("WASD move, Q/E rotate, wheel zoom, Space sound, F flip, ` overlay",
                           {12.0f, 12.0f}, 20.0f, Color::white);
        if (const auto line = overlay.draw(frame_time, inspected); line && !line->empty())
        {
            ember::core::log_info("console: {}", *line);
        }
        graphics.end_frame();
    }
}
