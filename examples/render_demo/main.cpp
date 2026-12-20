// Tries out render, animation, debug and assets: a grid of spinning sprites drawn by the render
// plugin through a camera the keys move, shapes under the mouse and the debug overlay on top.
//
// The animation plugin runs two kinds of animation:
// - Four flames play clips of flame.png, a sprite sheet of 4 x 3 frames: "burn" loops, "flare"
//   plays once when G is pressed. When the flare ends, the AnimationFinished event switches the
//   flames back to "burn".
// - Tweens: the flames breathe with a scale tween that goes back and forth, and T spreads the
//   sprites of the scene apart or brings them back, each a little after the one before.
//
// Also an example of how a game uses its files, all of them in assets/:
// - Every file is embedded with #embed, so the executable runs on its own.
// - settings.json holds the speeds and the size of the grid. It is read into DemoSettings with
//   ember::from_json, which needs no code for that struct.
// - scene.json holds the camera and the named sprites in the middle of the grid, with the
//   demo's own Spin component. The rest of the grid is created in code.
// - R reads assets/ from disk again and builds the demo anew, so the texture, the sound, the
//   scene and the settings can be edited while the demo runs.
// - F5 saves the entities of the scene, with where the camera is and how the sprites are
//   turned, to assets/_quicksave.json; F9 loads them back.
//
// Controls: WASD move, Q/E rotate, mouse wheel zoom, Space plays a sound, F flips the sprites,
// G flares the flames, T spreads the scene, R reads the files again, F5 saves, F9 loads, the key
// left of 1 shows the debug overlay, Escape quits.

import ember.animation;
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
using ember::Json;
using ember::JsonError;
using ember::Vec2;
using ember::animation::AnimationFinished;
using ember::assets::AssetCatalog;
using ember::assets::AssetError;
using ember::assets::AssetManager;
using ember::core::Application;
using ember::core::Stage;
using ember::ecs::Camera;
using ember::ecs::Easing;
using ember::ecs::Entity;
using ember::ecs::Sprite;
using ember::ecs::SpriteAnimation;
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
constexpr unsigned char flame_png[] = {
#embed "assets/flame.png"
};
constexpr unsigned char beep_wav[] = {
#embed "assets/beep.wav"
};
constexpr unsigned char scene_json[] = {
#embed "assets/scene.json"
};
constexpr unsigned char settings_json[] = {
#embed "assets/settings.json"
};

constexpr std::string_view texture_file = "checker.png";
constexpr std::string_view flame_file = "flame.png";
constexpr std::string_view sound_file = "beep.wav";
constexpr std::string_view scene_file = "scene.json";
constexpr std::string_view settings_file = "settings.json";
// Starts with "_", so git ignores it
constexpr std::string_view quicksave_file = "_quicksave.json";

constexpr int named_radius = 1;
constexpr int layer_count = 3;
constexpr int flame_layer = 5;
constexpr int shape_layer = 10;

// The flames stand on the grid cells two steps diagonally from the middle
constexpr int flame_distance = 2;
constexpr float flame_scale = 2.5f;
constexpr float flame_breath_scale = 2.8f;
constexpr auto flame_breath = std::chrono::duration<float>{1.1f};
// Each flame starts its clip a little later than the one before, so they do not flicker in step
constexpr auto flame_offset = std::chrono::duration<float>{0.23f};

// Frames of flame.png: 4 columns of 32 x 32 pixels, "burn" in the first two rows, "flare" in the
// third
constexpr Vec2 flame_frame_size{32.0f, 32.0f};
constexpr std::size_t flame_columns = 4;
constexpr std::size_t burn_frames = 8;
constexpr std::size_t flare_frames = 4;
constexpr auto burn_frame_time = std::chrono::duration<float>{0.09f};
constexpr auto flare_frame_time = std::chrono::duration<float>{0.08f};

// How far T moves the sprites of the scene from the middle, and how they get there
constexpr float spread_factor = 1.8f;
constexpr auto spread_time = std::chrono::duration<float>{0.6f};
constexpr auto spread_stagger = std::chrono::duration<float>{0.05f};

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

/// Position of an entity of the scene as the scene file placed it, so T can spread the scene
/// and bring it back to where it was.
struct Home
{
    /// Position in world units.
    Vec2 position{};
};

/// Settings read from settings.json. Members missing in the file keep these values.
struct DemoSettings
{
    /// Number of sprites along each side of the grid.
    int grid_size = 40;
    /// Distance between neighbouring sprites in pixels.
    float grid_spacing = 96.0f;
    /// Speed of the camera in screen pixels per second.
    float camera_speed = 400.0f;
    /// Speed of the camera's rotation in radians per second.
    float rotation_speed = 1.0f;
    /// Factor by which one step of the mouse wheel zooms.
    float zoom_step = 1.1f;
    /// Speed of the sprites created in code, in radians per second.
    float spin_speed = 0.5f;
};

/// What the demo has loaded and created, so all of it can be replaced when the files change.
struct DemoState
{
    /// Settings from settings.json.
    DemoSettings settings{};
    /// Sound played with Space; null without an audio device.
    Handle<ember::Sound> beep{};
    /// Entities from the scene file or the quicksave.
    std::vector<Entity> scene{};
    /// Sprites created in code around the scene.
    std::vector<Entity> grid{};
    /// Animated flames at the corners of the scene.
    std::vector<Entity> flames{};
    /// Whether T has spread the scene apart.
    bool is_spread = false;
};

// The assets folder next to this source file. Reading the files from there, and not from the
// folder the demo is started in, lets them be edited in place while the demo runs.
std::filesystem::path assets_folder()
{
    return std::filesystem::path{std::source_location::current().file_name()}.parent_path() /
           "assets";
}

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
    input.bind("flare", Key::G);
    input.bind("spread", Key::T);
    input.bind("reload", Key::R);
    input.bind("save", Key::F5);
    input.bind("load", Key::F9);
    input.bind("quit", Key::Escape);
}

void add_embedded_files(AssetCatalog& catalog)
{
    catalog.add(texture_file, std::as_bytes(std::span{checker_png}));
    catalog.add(flame_file, std::as_bytes(std::span{flame_png}));
    catalog.add(sound_file, std::as_bytes(std::span{beep_wav}));
    catalog.add(scene_file, std::as_bytes(std::span{scene_json}));
    catalog.add(settings_file, std::as_bytes(std::span{settings_json}));
}

// Settings that cannot be read are reported, and the demo goes on with the default values.
DemoSettings read_settings(const AssetCatalog& catalog)
{
    const std::optional<std::string_view> text = catalog.find_text(settings_file);
    if (!text)
    {
        return {};
    }
    std::expected<DemoSettings, JsonError> settings = Json::parse(*text).and_then(
        [](const Json& json) { return ember::from_json<DemoSettings>(json); });
    if (!settings)
    {
        ember::core::log_warning("{}: {}: {}; the default settings are used", settings_file,
                                 settings.error().path, settings.error().message);
        return {};
    }
    return *settings;
}

Handle<ember::Sound> load_beep(AssetManager& manager)
{
    const std::expected<Handle<ember::Sound>, AssetError> beep = manager.load_sound(sound_file);
    if (!beep)
    {
        ember::core::log_warning("{} cannot be loaded, the demo runs without sound", sound_file);
        return {};
    }
    return *beep;
}

// Replaces the entities of the scene with those of a scene file in the catalog. If the file
// cannot be loaded, the current scene stays.
void load_scene_file(World& world, std::string_view file)
{
    const std::optional<std::string_view> text = world.resource<AssetCatalog>().find_text(file);
    if (!text)
    {
        ember::core::log_warning("there is no file {}", file);
        return;
    }
    std::expected<std::vector<Entity>, JsonError> entities =
        ember::assets::load_scene(world, *text);
    if (!entities)
    {
        ember::core::log_error("{} cannot be loaded: {}: {}", file, entities.error().path,
                               entities.error().message);
        return;
    }

    DemoState& state = world.resource<DemoState>();
    for (const Entity entity : state.scene)
    {
        world.destroy(entity);
    }
    state.scene = *std::move(entities);
    state.is_spread = false;
    for (const Entity entity : state.scene)
    {
        if (world.has<Camera>(entity))
        {
            world.resource<ember::render::ActiveCamera>().entity = entity;
        }
        if (const Transform* transform = world.try_get<Transform>(entity))
        {
            world.add<Home>(entity, {transform->position});
        }
    }
}

// Fills the grid around the scene with sprites like those in the scene file.
void create_grid(World& world)
{
    DemoState& state = world.resource<DemoState>();
    for (const Entity entity : state.grid)
    {
        world.destroy(entity);
    }
    state.grid.clear();

    // The scene has loaded the texture already, so the manager returns the cached one
    const auto texture = world.resource<AssetManager>().load_texture(texture_file);
    if (!texture)
    {
        ember::core::log_error("{} cannot be loaded", texture_file);
        return;
    }

    constexpr std::array tints{orange, teal, yellow};
    const DemoSettings& settings = state.settings;
    for (int y = -settings.grid_size / 2; y < settings.grid_size / 2; ++y)
    {
        for (int x = -settings.grid_size / 2; x < settings.grid_size / 2; ++x)
        {
            // The middle of the grid is in the scene file, and flames stand on its corners
            const bool is_scene = std::abs(x) <= named_radius && std::abs(y) <= named_radius;
            const bool is_flame = std::abs(x) == flame_distance && std::abs(y) == flame_distance;
            if (is_scene || is_flame)
            {
                continue;
            }
            const int kind = std::abs(x + y) % layer_count;
            const float scale = 1.0f + static_cast<float>(kind);
            const Entity entity = world.create();
            world.add<Transform>(entity,
                                 {.position = {static_cast<float>(x) * settings.grid_spacing,
                                               static_cast<float>(y) * settings.grid_spacing},
                                  .scale = {scale, scale}});
            world.add<Sprite>(entity, {.texture = *texture,
                                       .tint = tints[static_cast<std::size_t>(kind)],
                                       .layer = kind});
            world.add<Spin>(entity, {settings.spin_speed});
            state.grid.push_back(entity);
        }
    }
}

// The clips of flame.png. A flame plays "burn" first, because it is the first clip.
std::vector<ember::ecs::AnimationClip> flame_clips()
{
    using ember::animation::grid_clip;
    return {grid_clip({.name = "burn",
                       .frame_size = flame_frame_size,
                       .columns = flame_columns,
                       .frame_count = burn_frames,
                       .frame_duration = burn_frame_time}),
            grid_clip({.name = "flare",
                       .frame_size = flame_frame_size,
                       .columns = flame_columns,
                       .first_frame = burn_frames,
                       .frame_count = flare_frames,
                       .frame_duration = flare_frame_time,
                       .is_looping = false})};
}

void create_flames(World& world)
{
    DemoState& state = world.resource<DemoState>();
    for (const Entity entity : state.flames)
    {
        world.destroy(entity);
    }
    state.flames.clear();

    const auto texture = world.resource<AssetManager>().load_texture(flame_file);
    if (!texture)
    {
        ember::core::log_error("{} cannot be loaded", flame_file);
        return;
    }

    const float distance = static_cast<float>(flame_distance) * state.settings.grid_spacing;
    constexpr std::array corners{Vec2{-1.0f, -1.0f}, Vec2{1.0f, -1.0f}, Vec2{-1.0f, 1.0f},
                                 Vec2{1.0f, 1.0f}};
    for (const Vec2 corner : corners)
    {
        const Entity flame = world.create();
        world.add<Transform>(flame,
                             {.position = corner * distance, .scale = {flame_scale, flame_scale}});
        world.add<Sprite>(flame, {.texture = *texture, .layer = flame_layer});
        world.add<SpriteAnimation>(
            flame, {.clips = flame_clips(),
                    .time = flame_offset * static_cast<float>(state.flames.size())});
        ember::animation::scale_to(world, flame, {flame_breath_scale, flame_breath_scale},
                                   {.duration = flame_breath,
                                    .easing = Easing::SineInOut,
                                    .repeat = ember::ecs::TweenRepeat::PingPong});
        state.flames.push_back(flame);
    }
}

// Builds the demo from the files in the catalog, whether embedded or read from disk.
void build_demo(World& world)
{
    DemoState& state = world.resource<DemoState>();
    state.settings = read_settings(world.resource<AssetCatalog>());
    state.beep = load_beep(world.resource<AssetManager>());
    load_scene_file(world, scene_file);
    create_grid(world);
    create_flames(world);
}

// Reads assets/ from disk over the embedded files, then builds the demo anew from them.
void reload_from_disk(World& world)
{
    const std::filesystem::path folder = assets_folder();
    const std::expected<std::size_t, AssetError> count =
        world.resource<AssetCatalog>().add_directory(folder);
    if (!count)
    {
        ember::core::log_warning("{} cannot be read, the demo keeps its files", folder.string());
        return;
    }
    ember::core::log_info("read {} files from {}", *count, folder.string());

    // The texture and the sound are decoded again from the new files. That makes the handles
    // of every sprite stale, so all of them are created again.
    DemoState& state = world.resource<DemoState>();
    for (const Entity entity : state.scene)
    {
        world.destroy(entity);
    }
    state.scene.clear();
    world.resource<AssetManager>().clear();
    build_demo(world);
}

// Saves only the entities of the scene; the grid is created in code anyway.
void quicksave(World& world)
{
    const std::filesystem::path path = assets_folder() / quicksave_file;
    std::ofstream file{path};
    file << ember::assets::save_scene(world, world.resource<DemoState>().scene);
    if (!file)
    {
        ember::core::log_warning("{} cannot be written", path.string());
        return;
    }
    ember::core::log_info("saved the scene to {}", path.string());
}

void quickload(World& world)
{
    const std::filesystem::path path = assets_folder() / quicksave_file;
    if (!world.resource<AssetCatalog>().add_file(path))
    {
        ember::core::log_warning("nothing is saved yet, press F5 first");
        return;
    }
    load_scene_file(world, quicksave_file);
}

void flare_flames(World& world)
{
    for (const Entity flame : world.resource<DemoState>().flames)
    {
        [[maybe_unused]] const bool found =
            ember::animation::play(world.get<SpriteAnimation>(flame), "flare");
    }
}

// Moves every sprite of the scene away from the middle, or back home, each a little later than
// the one before, so the scene unfolds instead of jumping
void spread_scene(World& world)
{
    DemoState& state = world.resource<DemoState>();
    state.is_spread = !state.is_spread;
    const float factor = state.is_spread ? spread_factor : 1.0f;
    float order = 0.0f;
    for (const Entity entity : state.scene)
    {
        const Home* home = world.try_get<Home>(entity);
        if (home == nullptr || !world.has<Sprite>(entity))
        {
            continue;
        }
        ember::animation::move_to(
            world, entity, home->position * factor,
            {.duration = spread_time, .delay = spread_stagger * order, .easing = Easing::BackOut});
        order += 1.0f;
    }
}

// A flare plays once; when it has ended, the flame burns on
void after_flares(World& world)
{
    for (const AnimationFinished& finished :
         world.resource<ember::core::EventBus>().read<AnimationFinished>())
    {
        if (finished.clip != "flare" || !world.is_alive(finished.entity))
        {
            continue;
        }
        if (SpriteAnimation* animation = world.try_get<SpriteAnimation>(finished.entity))
        {
            [[maybe_unused]] const bool found = ember::animation::play(*animation, "burn");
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
            audio->play_sound(world.resource<DemoState>().beep);
        }
    }
    if (input.is_action_pressed("flip"))
    {
        for (auto [entity, sprite] : world.view<Sprite>())
        {
            sprite.is_flipped_x = !sprite.is_flipped_x;
        }
    }
    if (input.is_action_pressed("flare"))
    {
        flare_flames(world);
    }
    if (input.is_action_pressed("spread"))
    {
        spread_scene(world);
    }
    if (input.is_action_pressed("reload"))
    {
        reload_from_disk(world);
    }
    if (input.is_action_pressed("save"))
    {
        quicksave(world);
    }
    if (input.is_action_pressed("load"))
    {
        quickload(world);
    }
}

void move_camera(World& world)
{
    if (is_typing(world))
    {
        return;
    }
    const Input& input = world.resource<Input>();
    const DemoSettings& settings = world.resource<DemoState>().settings;
    const float dt = world.resource<ember::core::Time>().delta.count();
    const Entity active = world.resource<ember::render::ActiveCamera>().entity;
    if (!world.is_alive(active) || !world.has<Camera>(active))
    {
        return;
    }
    Camera& camera = world.get<Camera>(active);
    camera.position += Vec2{input.axis("left", "right"), input.axis("up", "down")} *
                       settings.camera_speed * dt / camera.zoom;
    camera.rotation += input.axis("turn_left", "turn_right") * settings.rotation_speed * dt;
    camera.zoom *= std::pow(settings.zoom_step, input.mouse_wheel());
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
    const DemoState& state = world.resource<DemoState>();
    const Camera camera = ember::render::active_camera(world);
    auto& overlay = world.resource<ember::debug::DebugOverlay>();
    overlay.set_stat("sprites", std::format("{}", sprite_count));
    overlay.set_stat("scene entities", std::format("{}", state.scene.size()));
    overlay.set_stat("zoom", std::format("{:.2f}", camera.zoom));
    // The manager knows the file every handle was loaded from
    const AssetManager& manager = world.resource<AssetManager>();
    for (const Entity entity : state.scene)
    {
        if (const Sprite* sprite = world.try_get<Sprite>(entity))
        {
            overlay.set_stat("texture",
                             std::string{manager.name_of(sprite->texture).value_or("none")});
            break;
        }
    }
}

void draw_help(World& world)
{
    world.resource<Graphics>().draw_text("WASD move, Q/E rotate, wheel zoom, Space sound, F flip, "
                                         "G flare, T spread, R reload files, F5 save, F9 load, "
                                         "` overlay",
                                         {12.0f, 12.0f}, 20.0f, Color::white);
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
    app.add_plugin(ember::animation::AnimationPlugin{});
    app.add_system(Stage::Startup, "start_demo",
                   [](World& world)
                   {
                       bind_actions(world.resource<Input>());
                       add_embedded_files(world.resource<AssetCatalog>());
                       // The scene has Spin components, so the registry must know the type
                       world.resource<ember::ecs::ComponentRegistry>().register_component<Spin>();
                       world.insert_resource(DemoState{});
                       build_demo(world);
                   });
    app.add_system(Stage::Update, "handle_keys", handle_keys);
    app.add_system(Stage::Update, "move_camera", move_camera);
    app.add_system(Stage::Update, "spin_sprites", spin_sprites);
    app.add_system(Stage::Update, "after_flares", after_flares);
    app.add_system(Stage::PostUpdate, "mark_mouse", mark_mouse);
    app.add_system(Stage::PostUpdate, "show_stats", show_stats);

    // Systems of Stage::Render draw in the order they are added: the world, the help text,
    // then the overlay on top of everything.
    app.add_system(Stage::Render, "draw_help", draw_help);
    app.add_plugin(ember::debug::DebugPlugin{});

    app.run();
    return 0;
}
