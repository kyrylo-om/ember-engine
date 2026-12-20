// Tries out render, debug and assets: a grid of spinning sprites drawn by the render plugin
// through a camera the keys move, shapes under the mouse and the debug overlay on top.
//
// The texture, the sound and the scene are files in assets/, embedded into the executable with
// #embed and loaded through the asset manager. The scene holds the camera and the named sprites
// in the middle of the grid; the rest of the grid is created in code.
//
// Controls: WASD move, Q/E rotate, mouse wheel zoom, Space plays a sound, F flips the sprites,
// the key left of 1 shows the debug overlay, Escape quits.

import ember.assets;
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
using ember::assets::AssetCatalog;
using ember::assets::AssetManager;
using ember::core::Application;
using ember::core::Stage;
using ember::ecs::Camera;
using ember::ecs::Entity;
using ember::ecs::Sprite;
using ember::ecs::Transform;
using ember::ecs::World;
using ember::platform::Audio;
using ember::platform::Graphics;
using ember::platform::Input;
using ember::platform::Key;
using ember::render::CircleShape;
using ember::render::LineShape;
using ember::render::RectShape;
using ember::render::Shape;
using ember::render::ShapeQueue;

constexpr unsigned char checker_png[] = {
#embed "assets/checker.png"
};
constexpr unsigned char beep_wav[] = {
#embed "assets/beep.wav"
};
constexpr unsigned char scene_json[] = {
#embed "assets/scene.json"
};

constexpr int grid_size = 40;
constexpr int named_radius = 1;
constexpr float grid_spacing = 96.0f;
constexpr float camera_speed = 400.0f;
constexpr float rotation_speed = 1.0f;
constexpr float zoom_step = 1.1f;
constexpr float sprite_spin_speed = 0.5f;
constexpr int layer_count = 3;
constexpr int shape_layer = 10;

constexpr Color sky{24, 28, 44, 255};
constexpr Color orange{240, 140, 60, 255};
constexpr Color teal{60, 200, 180, 255};
constexpr Color yellow{240, 220, 80, 255};

/// Rotates the sprite of its entity at a constant speed.
struct Spin
{
    /// Speed in radians per second, clockwise.
    float speed = 0.0f;
};

/// Resources the demo loads at startup.
struct DemoAssets
{
    /// Sound played with Space; null without an audio device.
    Handle<ember::Sound> beep{};
};

void bind_actions(Input& input)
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

void add_files(AssetCatalog& catalog)
{
    catalog.add("checker.png", std::as_bytes(std::span{checker_png}));
    catalog.add("beep.wav", std::as_bytes(std::span{beep_wav}));
    catalog.add("scene.json", std::as_bytes(std::span{scene_json}));
}

DemoAssets load_assets(World& world)
{
    DemoAssets assets{};
    if (const auto beep = world.resource<AssetManager>().load_sound("beep.wav"))
    {
        assets.beep = *beep;
    }
    else
    {
        ember::core::log_warning("the sound cannot be loaded, the demo runs without sound");
    }
    return assets;
}

// Loads the scene file, then fills the rest of the grid with sprites like those in the scene.
void create_scene(World& world)
{
    const auto entities =
        ember::assets::load_scene(world, *world.resource<AssetCatalog>().find_text("scene.json"));
    if (!entities)
    {
        ember::core::log_error("the scene cannot be loaded: {}: {}", entities.error().path,
                               entities.error().message);
        return;
    }
    for (const Entity entity : *entities)
    {
        if (world.has<Camera>(entity))
        {
            world.resource<ember::render::ActiveCamera>().entity = entity;
        }
    }

    // Already loaded by the scene, so the manager returns the cached texture
    const auto texture = world.resource<AssetManager>().load_texture("checker.png");
    if (!texture)
    {
        ember::core::log_error("the texture cannot be loaded");
        return;
    }

    constexpr std::array tints{orange, teal, yellow};
    for (int y = -grid_size / 2; y < grid_size / 2; ++y)
    {
        for (int x = -grid_size / 2; x < grid_size / 2; ++x)
        {
            // The middle of the grid is in the scene file
            if (std::abs(x) <= named_radius && std::abs(y) <= named_radius)
            {
                continue;
            }
            const int kind = std::abs(x + y) % layer_count;
            const float scale = 1.0f + static_cast<float>(kind);
            const Entity entity = world.create();
            world.add<Transform>(entity, {.position = {static_cast<float>(x) * grid_spacing,
                                                       static_cast<float>(y) * grid_spacing},
                                          .scale = {scale, scale}});
            world.add<Sprite>(entity, {.texture = *texture,
                                       .tint = tints[static_cast<std::size_t>(kind)],
                                       .layer = kind});
            world.add<Spin>(entity, {sprite_spin_speed});
        }
    }
}

bool is_typing(const World& world)
{
    return world.resource<ember::debug::DebugOverlay>().is_console_focused();
}

void handle_keys(World& world)
{
    if (is_typing(world))
    {
        return;
    }
    const Input& input = world.resource<Input>();
    if (input.is_action_pressed("quit"))
    {
        world.resource<ember::core::EventBus>().publish(ember::core::ExitRequested{});
    }
    if (input.is_action_pressed("beep"))
    {
        if (Audio* audio = world.try_resource<Audio>(); audio != nullptr)
        {
            audio->play_sound(world.resource<DemoAssets>().beep);
        }
    }
    if (input.is_action_pressed("flip"))
    {
        for (auto [entity, sprite] : world.view<Sprite>())
        {
            sprite.is_flipped_x = !sprite.is_flipped_x;
        }
    }
}

void move_camera(World& world)
{
    if (is_typing(world))
    {
        return;
    }
    const Input& input = world.resource<Input>();
    const float dt = world.resource<ember::core::Time>().delta.count();
    const Entity active = world.resource<ember::render::ActiveCamera>().entity;
    if (!world.is_alive(active) || !world.has<Camera>(active))
    {
        return;
    }
    Camera& camera = world.get<Camera>(active);
    camera.position += Vec2{input.axis("left", "right"), input.axis("up", "down")} * camera_speed *
                       dt / camera.zoom;
    camera.rotation += input.axis("turn_left", "turn_right") * rotation_speed * dt;
    camera.zoom *= std::pow(zoom_step, input.mouse_wheel());
}

void spin_sprites(World& world)
{
    const float dt = world.resource<ember::core::Time>().delta.count();
    for (auto [entity, spin, transform] : world.view<const Spin, Transform>())
    {
        transform.rotation += spin.speed * dt;
    }
}

// Runs after the camera has moved, so the shapes stay under the mouse.
void mark_mouse(World& world)
{
    const Vec2 mouse = ember::platform::screen_to_world(ember::render::active_view(world),
                                                        world.resource<Input>().mouse_position());
    ShapeQueue& shapes = world.resource<ShapeQueue>();
    shapes.add(Shape{CircleShape{mouse, 24.0f, true}, Color::red, shape_layer});
    shapes.add(Shape{LineShape{{}, mouse, 2.0f}, Color::green, shape_layer});
    shapes.add(
        Shape{RectShape{{{-48.0f, -48.0f}, {96.0f, 96.0f}}, 3.0f}, Color::white, shape_layer});
}

void show_stats(World& world)
{
    std::size_t sprite_count = 0;
    for ([[maybe_unused]] auto [entity, sprite] : world.view<const Sprite>())
    {
        ++sprite_count;
    }
    const Camera camera = ember::render::active_camera(world);
    auto& overlay = world.resource<ember::debug::DebugOverlay>();
    overlay.set_stat("sprites", std::format("{}", sprite_count));
    overlay.set_stat("zoom", std::format("{:.2f}", camera.zoom));
}

void draw_help(World& world)
{
    world.resource<Graphics>().draw_text(
        "WASD move, Q/E rotate, wheel zoom, Space sound, F flip, ` overlay", {12.0f, 12.0f}, 20.0f,
        Color::white);
}

} // namespace

int main()
{
    Application app;
    app.add_plugin(ember::platform::PlatformPlugin{
        .settings = {.window = {.title = "Ember render demo", .is_resizable = true},
                     .clear_color = sky}});
    // Without a window there is nothing to draw on; the plugin has already logged the reason.
    if (!app.is_running())
    {
        return 1;
    }

    app.add_plugin(ember::assets::AssetsPlugin{});
    app.add_plugin(ember::render::RenderPlugin{});
    app.add_system(Stage::Startup, "start_demo",
                   [](World& world)
                   {
                       bind_actions(world.resource<Input>());
                       add_files(world.resource<AssetCatalog>());
                       // The scene has Spin components, so the registry must know the type
                       world.resource<ember::ecs::ComponentRegistry>().register_component<Spin>();
                       world.insert_resource(load_assets(world));
                       create_scene(world);
                   });
    app.add_system(Stage::Update, "handle_keys", handle_keys);
    app.add_system(Stage::Update, "move_camera", move_camera);
    app.add_system(Stage::Update, "spin_sprites", spin_sprites);
    app.add_system(Stage::PostUpdate, "mark_mouse", mark_mouse);
    app.add_system(Stage::PostUpdate, "show_stats", show_stats);

    // Systems of Stage::Render draw in the order they are added: the world, the help text,
    // then the overlay on top of everything.
    app.add_system(Stage::Render, "draw_help", draw_help);
    app.add_plugin(ember::debug::DebugPlugin{});

    app.run();
    return 0;
}
