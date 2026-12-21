// Yozakura ("cherry blossoms at night"): a small game that shows the engine at work. A girl
// runs and jumps under falling petals and catches spirit flames that drift down from the sky.
// Every spirit that reaches the ground costs a life.
//
// The pictures and sounds are made in code (see art.cppm and sound.cppm), so the game needs
// no asset files.
import yozakura.art;
import yozakura.sound;
import ember.common;
import ember.core;
import ember.ecs;
import ember.particles;
import ember.physics;
import ember.platform;
import ember.render;
import std;
#if EMBER_DEBUG
import ember.debug;
#endif

using ember::Color;
using ember::Handle;
using ember::Rect;
using ember::Vec2;
using ember::core::Application;
using ember::core::EventBus;
using ember::core::Seconds;
using ember::core::Stage;
using ember::core::Time;
using ember::ecs::BodyType;
using ember::ecs::Collider;
using ember::ecs::ColliderShape;
using ember::ecs::Commands;
using ember::ecs::Emitter;
using ember::ecs::Entity;
using ember::ecs::Name;
using ember::ecs::RigidBody;
using ember::ecs::Sprite;
using ember::ecs::Transform;
using ember::ecs::Velocity;
using ember::ecs::World;
using ember::platform::Audio;
using ember::platform::Graphics;
using ember::platform::Input;
using ember::platform::Key;
using ember::platform::Window;
using ember::render::CircleShape;
using ember::render::LineShape;
using ember::render::RectShape;
using ember::render::Shape;
using ember::render::ShapeQueue;
using yozakura::Frame;
namespace physics = ember::physics;
namespace platform = ember::platform;

namespace
{

constexpr float pi = std::numbers::pi_v<float>;
// Direction of emitters that emit downwards; y points down.
constexpr float down = pi / 2.0f;
constexpr float opaque = 255.0f;

// ---------------------------------------------------------------------------------------
// Layout of the scene, in world units. The scene is as large as the window when it opens,
// so one unit is one pixel until the window is resized.
// ---------------------------------------------------------------------------------------

constexpr int window_width = 960;
constexpr int window_height = 540;
constexpr Vec2 scene_size{static_cast<float>(window_width), static_cast<float>(window_height)};
constexpr float ground_y = 470.0f;

constexpr Color clear_color{10, 6, 30, 255};
constexpr Color text_color{255, 236, 246, 255};
constexpr Color dim_text_color{206, 176, 208, 255};
constexpr Color text_shadow{20, 6, 36, 200};
constexpr Color bar_color{0, 0, 0, 255};
constexpr Color spirit_blue{96, 224, 255, 255};
constexpr Color spirit_gold{255, 208, 96, 255};

// Returns a color with another alpha, from 0 (transparent) to 1 (opaque).
constexpr Color faded(Color color, float alpha)
{
    color.a = static_cast<std::uint8_t>(std::clamp(alpha, 0.0f, 1.0f) * opaque);
    return color;
}

// The scene always has the same size in world units. When the window has another size, the
// scene is scaled to fit into it and centered.
platform::View scene_view(Vec2 window_size, Vec2 shake = {})
{
    return {.target = scene_size / 2.0f + shake,
            .offset = window_size / 2.0f,
            .zoom = std::min(window_size.x / scene_size.x, window_size.y / scene_size.y)};
}

// Draw order of the scene, from the back to the front. Within one layer the render system
// draws the sprites before the shapes, so every step that puts shapes over sprites, or sprites
// over shapes, has a layer of its own.
namespace layer
{

constexpr int sky = 0;
constexpr int stars = 1;
constexpr int moon_outer_halo = 2;
constexpr int moon_inner_halo = 3;
constexpr int moon = 4;
constexpr int clouds = 5;
constexpr int mountain = 6;
constexpr int mist = 7;
constexpr int hills = 8;
constexpr int gate = 9;
constexpr int lantern_posts = 10;
constexpr int lantern_glow = 11;
constexpr int lanterns = 12;
constexpr int tree = 13;
constexpr int ground = 14;
constexpr int spirit_glow = 15;
constexpr int spirits = 16;
constexpr int afterimages = 17;
constexpr int girl_shadow = 18;
constexpr int girl = 19;

} // namespace layer

// ---------------------------------------------------------------------------------------
// Components, resources and events of the game.
// ---------------------------------------------------------------------------------------

/// The girl controlled by the player.
struct Player
{
    bool is_facing_left = false;
    bool is_on_ground = true;
    bool is_running = false;
    /// Time until she leaves the next shadow behind her.
    Seconds until_afterimage{};
    /// Time the current dash still lasts; zero when she is not dashing.
    Seconds dash_remaining{};
    /// Time until she can dash again.
    Seconds dash_cooldown{};
};

/// A shadow the girl leaves behind while she moves: her shape at that moment, fading out. Its
/// sprite holds the frame and the direction she had.
struct Afterimage
{
};

/// The picture of the girl. It is a separate entity from her body, so that it can move a
/// little while she breathes without moving the body that physics simulates.
struct GirlPicture
{
};

/// The shadow of the girl on the ground.
struct GroundShadow
{
};

/// Makes the round sprite of its entity grow and shrink, like a light that breathes or flickers.
struct Pulse
{
    /// Middle size of the sprite in world units.
    float diameter = 0.0f;
    /// How much the size grows and shrinks around the middle.
    float amplitude = 0.0f;
    /// Speed of the pulse in radians per second.
    float speed = 0.0f;
    /// Offset of the pulse, so lights do not pulse in step.
    float phase = 0.0f;
};

/// Moves a cloud to the right; a cloud that leaves the scene comes back in on the left.
struct Drift
{
    /// Position of the cloud at the start of the game.
    float start_x = 0.0f;
    /// Width of the cloud; it leaves the scene only when it is out of sight.
    float width = 0.0f;
    /// Speed in world units per second.
    float speed = 0.0f;
};

/// A spirit flame that drifts down and can be caught.
struct Spirit
{
    /// Horizontal position around which the spirit sways.
    float center_x = 0.0f;
    /// Offset of the sway, so the spirits do not move in step.
    float phase = 0.0f;
    float fall_speed = 0.0f;
    /// A golden spirit is rarer and faster and is worth more points.
    bool is_golden = false;
};

/// Points that float up from the place where a spirit was caught.
struct FloatingScore
{
    int points = 0;
};

/// Destroys its entity when the time runs out.
struct Expiring
{
    Seconds remaining{};
    /// The time the entity started with; drawing uses the ratio to fade it out.
    Seconds lifetime{};
};

/// Registers the components of the game, so that tools such as the debug inspector show them.
void register_components(ember::ecs::ComponentRegistry& registry)
{
    registry.register_component<Player>();
    registry.register_component<Afterimage>();
    registry.register_component<GirlPicture>();
    registry.register_component<GroundShadow>();
    registry.register_component<Pulse>();
    registry.register_component<Drift>();
    registry.register_component<Spirit>();
    registry.register_component<FloatingScore>();
    registry.register_component<Expiring>();
}

/// Published when the player touches a spirit.
struct SpiritCaught
{
    Vec2 position{};
    bool is_golden = false;
};

/// Published when a spirit reaches the ground.
struct SpiritLost
{
    Vec2 position{};
};

constexpr int max_lives = 3;

/// State of the whole game.
struct Game
{
    bool is_over = false;
    int score = 0;
    int best_score = 0;
    int lives = max_lives;
    Seconds until_next_spirit{1.0f};
    /// Time the screen still shakes after a spirit was lost.
    Seconds shake_remaining{};
    /// Offset of the view in this frame, from the shake.
    Vec2 shake_offset{};
    bool is_music_muted = false;
    std::mt19937 random{2027};
};

struct GameAssets
{
    Handle<ember::Texture> girl{};
    Handle<ember::Texture> girl_silhouette{};
    Handle<ember::Texture> glow{};
    Handle<ember::Texture> sky{};
    Handle<ember::Texture> moon{};
    Handle<ember::Texture> mountain{};
    Handle<ember::Texture> hills{};
    Handle<ember::Texture> cloud{};
    Handle<ember::Texture> shadow{};
    Handle<ember::Texture> heart{};
    Handle<ember::Texture> vignette{};
    Handle<ember::Sound> chime{};
    Handle<ember::Sound> golden_chime{};
    Handle<ember::Sound> miss{};
    Handle<ember::Sound> dash{};
    Handle<ember::Music> music{};
};

// Screen pixels per sprite pixel.
constexpr float girl_scale = 4.0f;
constexpr Vec2 girl_size = yozakura::frame_size * girl_scale;

constexpr float run_speed = 320.0f;
constexpr float jump_speed = 680.0f;
constexpr float gravity = 1700.0f;
// Part of the upward speed that is kept when the jump key is released early, which makes a
// short press a low jump.
constexpr float short_jump_factor = 0.45f;
constexpr float player_ground_y = ground_y - girl_size.y / 2.0f;
// How far below her feet the ray that looks for the ground reaches.
constexpr float ground_probe_length = 4.0f;
// A body resting on the ground can keep a tiny speed from the physics solver, so only faster
// upward movement counts as rising.
constexpr float rising_speed = 1.0f;

// The ground and the walls at the edges of the scene are static bodies, thick enough that
// nothing passes through them, and the walls far higher than she can jump.
constexpr float ground_thickness = 100.0f;
constexpr float wall_thickness = 100.0f;
constexpr float wall_height = scene_size.y * 3.0f;

// A dash is a short rush straight ahead, also in the air. It cannot be repeated at once.
constexpr float dash_speed = 1000.0f;
constexpr Seconds dash_duration{0.16f};
constexpr Seconds dash_cooldown{0.7f};

constexpr Seconds afterimage_interval{0.045f};
// During a dash the shadows follow each other more closely.
constexpr Seconds dash_afterimage_interval{0.012f};
constexpr Seconds afterimage_lifetime{0.32f};
constexpr Color afterimage_color{70, 26, 130, 255};
constexpr float strongest_afterimage = 0.5f;

constexpr float spirit_radius = 11.0f;
constexpr float spirit_glow_diameter = 96.0f;
constexpr float spirit_glow_pulse_speed = 6.0f;
constexpr float spirit_glow_pulse = 14.0f;
constexpr float spirit_glow_alpha = 0.55f;
constexpr float catch_distance = 54.0f;
constexpr float spawn_margin = 60.0f;
constexpr float spawn_y = -30.0f;
constexpr int golden_points = 5;
constexpr float music_volume = 0.5f;

// ---------------------------------------------------------------------------------------
// Emitters.
// ---------------------------------------------------------------------------------------

// Petals that fall slowly from above the window and drift with the wind.
Emitter petal_emitter()
{
    Emitter emitter{};
    emitter.emission_rate = 5.0f;
    emitter.lifetime = Seconds{10.0f};
    emitter.min_speed = 35.0f;
    emitter.max_speed = 75.0f;
    emitter.direction = down;
    emitter.spread = 0.7f;
    emitter.acceleration = {10.0f, 3.0f};
    emitter.start_color = {255, 196, 216, 240};
    emitter.end_color = {255, 140, 180, 0};
    emitter.start_size = 7.0f;
    emitter.end_size = 4.0f;
    return emitter;
}

// Petals that leave the crown of the tree in every direction and then fall.
Emitter tree_petal_emitter()
{
    Emitter emitter = petal_emitter();
    emitter.emission_rate = 9.0f;
    emitter.lifetime = Seconds{5.0f};
    emitter.min_speed = 20.0f;
    emitter.max_speed = 90.0f;
    emitter.spread = pi;
    emitter.acceleration = {-6.0f, 40.0f};
    return emitter;
}

// The flame that rises from a spirit.
Emitter flame_emitter(Color color)
{
    Emitter emitter{};
    emitter.emission_rate = 34.0f;
    emitter.lifetime = Seconds{0.55f};
    emitter.min_speed = 20.0f;
    emitter.max_speed = 70.0f;
    emitter.direction = -down;
    emitter.spread = 0.45f;
    emitter.start_color = color;
    emitter.end_color = faded(color, 0.0f);
    emitter.start_size = 8.0f;
    emitter.end_size = 2.0f;
    return emitter;
}

// One burst in all directions where a spirit was caught.
Emitter burst_emitter(Color color, std::uint32_t count)
{
    Emitter emitter{};
    emitter.is_emitting = false;
    emitter.burst_count = count;
    emitter.lifetime = Seconds{0.9f};
    emitter.min_speed = 80.0f;
    emitter.max_speed = 340.0f;
    emitter.spread = pi;
    emitter.acceleration = {0.0f, 420.0f};
    emitter.start_color = Color::white;
    emitter.end_color = faded(color, 0.0f);
    emitter.start_size = 7.0f;
    emitter.end_size = 1.0f;
    return emitter;
}

// Dark smoke that rises where a spirit reached the ground.
Emitter smoke_emitter()
{
    Emitter emitter{};
    emitter.is_emitting = false;
    emitter.burst_count = 26;
    emitter.lifetime = Seconds{0.9f};
    emitter.min_speed = 20.0f;
    emitter.max_speed = 110.0f;
    emitter.direction = -down;
    emitter.spread = 1.1f;
    emitter.acceleration = {0.0f, -60.0f};
    emitter.start_color = {120, 90, 170, 220};
    emitter.end_color = {40, 20, 70, 0};
    emitter.start_size = 6.0f;
    emitter.end_size = 12.0f;
    return emitter;
}

// ---------------------------------------------------------------------------------------
// Sprites.
// ---------------------------------------------------------------------------------------

constexpr std::array<float, 3> lantern_positions{420.0f, 540.0f, 660.0f};
constexpr float lantern_y = 318.0f;

// The shadow on the ground shrinks and fades as she jumps higher.
constexpr Vec2 ground_shadow_size{84.0f, 18.0f};
constexpr float ground_shadow_offset = 2.0f;
constexpr float ground_shadow_alpha = 0.6f;

// Scale that stretches a texture to a size in world units.
Vec2 scale_to(const Graphics& graphics, Handle<ember::Texture> texture, Vec2 size)
{
    const Vec2 texture_size = graphics.texture_size(texture).value_or({1.0f, 1.0f});
    return {size.x / texture_size.x, size.y / texture_size.y};
}

// Creates an entity that shows a whole texture with its center at a point, stretched to a size.
Entity add_image(World& world, Handle<ember::Texture> texture, Vec2 center, Vec2 size, int layer,
                 Color tint = Color::white)
{
    const Entity entity = world.create();
    world.add<Transform>(entity, {.position = center,
                                  .scale = scale_to(world.resource<Graphics>(), texture, size)});
    world.add<Sprite>(entity, {.texture = texture, .tint = tint, .layer = layer});
    return entity;
}

// Part of the sprite sheet of the girl, or of its silhouette, that holds one frame.
Rect frame_source(Frame frame)
{
    return {.position = {yozakura::frame_size.x * static_cast<float>(frame), 0.0f},
            .size = yozakura::frame_size};
}

// ---------------------------------------------------------------------------------------
// Starting the game.
// ---------------------------------------------------------------------------------------

GameAssets load_assets(World& world, std::span<const std::byte> music)
{
    Graphics& graphics = world.resource<Graphics>();
    const auto texture = [&graphics](const platform::Image& image)
    {
        return graphics.create_texture(image).value_or({});
    };

    GameAssets assets{};
    const platform::Image girl = yozakura::girl_sheet();
    assets.girl = texture(girl);
    assets.girl_silhouette = texture(yozakura::silhouette_of(girl));
    assets.glow = texture(yozakura::glow_image());
    assets.sky = texture(yozakura::sky_image());
    assets.moon = texture(yozakura::moon_image());
    assets.mountain = texture(yozakura::mountain_image());
    assets.hills = texture(yozakura::hills_image());
    assets.cloud = texture(yozakura::cloud_image());
    assets.shadow = texture(yozakura::shadow_image());
    assets.heart = texture(yozakura::heart_image());
    assets.vignette = texture(yozakura::vignette_image());

    // Without an audio device the handles stay empty, and playing them does nothing.
    if (Audio* audio = world.try_resource<Audio>(); audio != nullptr)
    {
        assets.chime = audio->load_sound(yozakura::chime_wav(), ".wav").value_or({});
        assets.golden_chime = audio->load_sound(yozakura::golden_chime_wav(), ".wav").value_or({});
        assets.miss = audio->load_sound(yozakura::miss_wav(), ".wav").value_or({});
        assets.dash = audio->load_sound(yozakura::dash_wav(), ".wav").value_or({});
        assets.music = audio->load_music(music, ".wav").value_or({});
        audio->set_music_volume(assets.music, music_volume);
        audio->play_music(assets.music);
    }
    return assets;
}

void bind_keys(Input& input)
{
    input.bind("left", Key::A);
    input.bind("left", Key::Left);
    input.bind("right", Key::D);
    input.bind("right", Key::Right);
    input.bind("jump", Key::Space);
    input.bind("jump", Key::W);
    input.bind("jump", Key::Up);
    input.bind("restart", Key::Enter);
    input.bind("mute", Key::M);
    input.bind("dash", Key::LeftShift);
    input.bind("dash", Key::RightShift);
    input.bind("dash", Key::J);
    input.bind("quit", Key::Escape);
}

// Adds a static body that the girl cannot pass through.
void add_obstacle(World& world, Vec2 center, Vec2 size)
{
    const Entity obstacle = world.create();
    world.add<Transform>(obstacle, {.position = center});
    world.add<RigidBody>(obstacle, {.type = BodyType::Static});
    world.add<Collider>(obstacle, {.shape = ColliderShape::Box, .size = size});
}

void add_sky(World& world, const GameAssets& assets)
{
    add_image(world, assets.sky, {scene_size.x / 2.0f, ground_y / 2.0f}, {scene_size.x, ground_y},
              layer::sky);
}

void add_moon(World& world, const GameAssets& assets)
{
    constexpr Vec2 center{600.0f, 122.0f};
    constexpr float diameter = 150.0f;
    constexpr float halo_diameter = 520.0f;
    constexpr float inner_halo_diameter = 280.0f;
    constexpr Color halo_color{255, 130, 190, 70};
    constexpr Color inner_halo_color{255, 210, 230, 110};
    // The halo slowly grows and shrinks, as if the moon were breathing.
    constexpr float pulse_speed = 0.8f;
    constexpr float pulse_size = 18.0f;

    const Entity halo = add_image(world, assets.glow, center, {halo_diameter, halo_diameter},
                                  layer::moon_outer_halo, halo_color);
    world.add<Pulse>(halo, {halo_diameter, pulse_size, pulse_speed});
    world.add<Name>(halo, {"moon halo"});
    const Entity inner_halo =
        add_image(world, assets.glow, center, {inner_halo_diameter, inner_halo_diameter},
                  layer::moon_inner_halo, inner_halo_color);
    world.add<Pulse>(inner_halo, {inner_halo_diameter, pulse_size, pulse_speed});
    world.add<Name>(add_image(world, assets.moon, center, {diameter, diameter}, layer::moon),
                    {"moon"});
}

void add_clouds(World& world, const GameAssets& assets)
{
    struct Cloud
    {
        float start_x = 0.0f;
        float y = 0.0f;
        Vec2 size{};
        float speed = 0.0f;
        std::uint8_t alpha = 0;
    };
    constexpr std::array<Cloud, 4> clouds{
        Cloud{100.0f, 90.0f, {300.0f, 80.0f}, 9.0f, 70},
        Cloud{560.0f, 150.0f, {380.0f, 90.0f}, 14.0f, 90},
        Cloud{820.0f, 60.0f, {240.0f, 60.0f}, 6.0f, 60},
        Cloud{340.0f, 210.0f, {420.0f, 70.0f}, 18.0f, 50},
    };
    constexpr Color cloud_color{196, 150, 214, 255};

    for (const Cloud& cloud : clouds)
    {
        Color tint = cloud_color;
        tint.a = cloud.alpha;
        const Entity entity = add_image(world, assets.cloud, {cloud.start_x, cloud.y}, cloud.size,
                                        layer::clouds, tint);
        world.add<Drift>(entity,
                         {.start_x = cloud.start_x, .width = cloud.size.x, .speed = cloud.speed});
        world.add<Name>(entity, {"cloud"});
    }
}

void add_landscape(World& world, const GameAssets& assets)
{
    constexpr Vec2 mountain_size{640.0f, 240.0f};
    constexpr float mountain_x = 330.0f;
    constexpr float hills_height = 128.0f;
    // Mist at the foot of the mountain, which makes it look far away.
    constexpr Vec2 mist_size{1100.0f, 190.0f};
    constexpr Color mist_color{232, 112, 150, 90};

    add_image(world, assets.mountain, {mountain_x, ground_y - mountain_size.y / 2.0f},
              mountain_size, layer::mountain);
    add_image(world, assets.glow, {scene_size.x / 2.0f, ground_y}, mist_size, layer::mist,
              mist_color);
    add_image(world, assets.hills, {scene_size.x / 2.0f, ground_y - hills_height / 2.0f},
              {scene_size.x, hills_height}, layer::hills);
}

void add_lantern_lights(World& world, const GameAssets& assets)
{
    constexpr float glow_diameter = 170.0f;
    constexpr float flicker_speed = 5.0f;
    constexpr float flicker_size = 14.0f;
    constexpr Color glow_color{255, 130, 70, 120};

    for (const float x : lantern_positions)
    {
        const Entity light = add_image(world, assets.glow, {x, lantern_y},
                                       {glow_diameter, glow_diameter}, layer::lantern_glow,
                                       glow_color);
        // Each lantern flickers at its own moment.
        world.add<Pulse>(light, {glow_diameter, flicker_size, flicker_speed, x});
        world.add<Name>(light, {"lantern light"});
    }
}

void add_girl(World& world, const GameAssets& assets)
{
    const Entity player = world.create();
    world.add<Transform>(player, {.position = {scene_size.x / 2.0f, player_ground_y}});
    world.add<Velocity>(player);
    // She must not tip over. Without friction she neither sticks to a wall she runs into nor
    // slows down when she lands while running; her speed comes from the keys anyway.
    world.add<RigidBody>(player, {.friction = 0.0f, .is_rotation_fixed = true});
    world.add<Collider>(player, {.shape = ColliderShape::Box, .size = girl_size});
    world.add<Player>(player);
    world.add<Name>(player, {"girl"});

    // The picture and the shadow follow the body; show_girl() moves them every frame.
    const Entity picture = world.create();
    world.add<Transform>(picture, {.position = {scene_size.x / 2.0f, player_ground_y},
                                   .scale = {girl_scale, girl_scale}});
    world.add<Sprite>(picture, {.texture = assets.girl,
                                .source = frame_source(Frame::Standing),
                                .layer = layer::girl});
    world.add<GirlPicture>(picture);

    const Entity shadow = add_image(world, assets.shadow, {scene_size.x / 2.0f, ground_y},
                                    ground_shadow_size, layer::girl_shadow);
    world.add<GroundShadow>(shadow);
}

void create_scene(World& world)
{
    // Looks at the middle of the scene. The render system and the particles draw the world
    // through it, and the HUD uses the same view without the shake.
    const Entity camera = world.create();
    world.add<ember::ecs::Camera>(camera, {.position = scene_size / 2.0f});
    world.add<Name>(camera, {"camera"});
    world.resource<ember::render::ActiveCamera>().entity = camera;

    const GameAssets& assets = world.resource<GameAssets>();
    add_sky(world, assets);
    add_moon(world, assets);
    add_clouds(world, assets);
    add_landscape(world, assets);
    add_lantern_lights(world, assets);
    add_girl(world, assets);

    add_obstacle(world, {scene_size.x / 2.0f, ground_y + ground_thickness / 2.0f},
                 {scene_size.x, ground_thickness});
    add_obstacle(world, {-wall_thickness / 2.0f, scene_size.y / 2.0f},
                 {wall_thickness, wall_height});
    add_obstacle(world, {scene_size.x + wall_thickness / 2.0f, scene_size.y / 2.0f},
                 {wall_thickness, wall_height});

    constexpr Vec2 tree_crown{830.0f, 230.0f};
    const Entity tree_petals = world.create();
    world.add<Transform>(tree_petals, {.position = tree_crown});
    world.add<Emitter>(tree_petals, tree_petal_emitter());
    world.add<Name>(tree_petals, {"tree petals"});

    constexpr int petal_emitter_count = 7;
    constexpr float petal_emitter_y = -20.0f;
    for (int index = 0; index < petal_emitter_count; ++index)
    {
        const float x =
            scene_size.x * static_cast<float>(index) / static_cast<float>(petal_emitter_count - 1);
        const Entity petals = world.create();
        world.add<Transform>(petals, {.position = {x, petal_emitter_y}});
        world.add<Emitter>(petals, petal_emitter());
    }
}

// ---------------------------------------------------------------------------------------
// Systems of the game logic.
// ---------------------------------------------------------------------------------------

// Chooses the frame of the sprite sheet for the state of the girl.
Frame animation_frame(const Player& player, float elapsed)
{
    constexpr float steps_per_second = 10.0f;
    constexpr std::array run_cycle{Frame::Striding, Frame::Standing, Frame::Passing,
                                   Frame::Standing};
    constexpr float blink_interval = 3.2f;
    constexpr float blink_duration = 0.14f;

    if (!player.is_on_ground)
    {
        return Frame::Jumping;
    }
    if (player.is_running)
    {
        const auto step = static_cast<std::size_t>(elapsed * steps_per_second);
        return run_cycle[step % run_cycle.size()];
    }
    return std::fmod(elapsed, blink_interval) < blink_duration ? Frame::Blinking : Frame::Standing;
}

void start_new_game(World& world)
{
    Game& game = world.resource<Game>();
    game.is_over = false;
    game.score = 0;
    game.lives = max_lives;
    game.until_next_spirit = Seconds{1.0f};
    for (auto [entity, spirit] : world.view<const Spirit>())
    {
        world.commands().destroy(entity);
    }
}

void play(World& world, Handle<ember::Sound> sound, float volume)
{
    if (Audio* audio = world.try_resource<Audio>(); audio != nullptr)
    {
        audio->play_sound(sound, volume);
    }
}

// True while the console of the debug overlay takes the typed text, so the keys must not move
// the girl.
bool is_console_typing([[maybe_unused]] const World& world)
{
#if EMBER_DEBUG
    return world.resource<ember::debug::DebugOverlay>().is_console_focused();
#else
    return false;
#endif
}

void handle_keys(World& world)
{
    if (is_console_typing(world))
    {
        return;
    }
    const Input& input = world.resource<Input>();
    Game& game = world.resource<Game>();

    if (input.is_action_pressed("quit"))
    {
        world.resource<EventBus>().publish(ember::core::ExitRequested{});
    }
    if (input.is_action_pressed("mute"))
    {
        game.is_music_muted = !game.is_music_muted;
        if (Audio* audio = world.try_resource<Audio>(); audio != nullptr)
        {
            audio->set_music_volume(world.resource<GameAssets>().music,
                                    game.is_music_muted ? 0.0f : music_volume);
        }
    }
    if (game.is_over && input.is_action_pressed("restart"))
    {
        start_new_game(world);
    }

    const Seconds delta = world.resource<Time>().delta;
    bool is_dash_started = false;
    for (auto [entity, player, velocity] : world.view<Player, Velocity>())
    {
        const float direction = input.axis("left", "right");
        velocity.value.x = direction * run_speed;
        player.is_running = direction != 0.0f;
        if (player.is_running)
        {
            player.is_facing_left = direction < 0.0f;
        }
        if (player.is_on_ground && input.is_action_pressed("jump"))
        {
            velocity.value.y = -jump_speed;
            player.is_on_ground = false;
        }
        if (input.is_action_released("jump") && velocity.value.y < 0.0f)
        {
            velocity.value.y *= short_jump_factor;
        }

        player.dash_remaining = std::max(Seconds::zero(), player.dash_remaining - delta);
        player.dash_cooldown = std::max(Seconds::zero(), player.dash_cooldown - delta);
        if (input.is_action_pressed("dash") && player.dash_cooldown == Seconds::zero())
        {
            player.dash_remaining = dash_duration;
            player.dash_cooldown = dash_cooldown;
            is_dash_started = true;
        }
        if (player.dash_remaining > Seconds::zero())
        {
            // A dash goes the way she faces and ignores the keys until it ends. Its vertical
            // speed is reset every frame, so gravity bends it only by a few pixels.
            velocity.value = {player.is_facing_left ? -dash_speed : dash_speed, 0.0f};
        }
    }

    if (is_dash_started)
    {
        constexpr float dash_volume = 0.5f;
        play(world, world.resource<GameAssets>().dash, dash_volume);
    }
}

// A short ray from her center down past her feet tells whether she stands on something. It
// does not hit her own collider, because it starts inside it. While she moves up she has just
// jumped, even if the ground is still within reach of the ray.
void find_ground(World& world)
{
    for (auto [entity, player, transform, velocity] :
         world.view<Player, const Transform, const Velocity>())
    {
        const Vec2 below_feet =
            transform.position + Vec2{0.0f, girl_size.y / 2.0f + ground_probe_length};
        const bool is_rising = velocity.value.y < -rising_speed;
        player.is_on_ground =
            !is_rising && physics::raycast(world, transform.position, below_feet).has_value();
    }
}

// While the girl runs or jumps, she leaves shadows of herself behind, a few every second.
void leave_afterimages(World& world)
{
    const Time& time = world.resource<Time>();
    const auto elapsed = static_cast<float>(time.elapsed.count());
    for (auto [entity, player, transform] : world.view<Player, const Transform>())
    {
        const bool is_dashing = player.dash_remaining > Seconds::zero();
        const bool is_moving = player.is_running || !player.is_on_ground || is_dashing;
        player.until_afterimage -= time.delta;
        if (!is_moving || player.until_afterimage > Seconds::zero())
        {
            continue;
        }
        player.until_afterimage = is_dashing ? dash_afterimage_interval : afterimage_interval;

        // The world is changed through commands, because this system is iterating over it;
        // the scheduler applies them after the stage.
        Commands& commands = world.commands();
        const Entity afterimage = commands.create();
        commands.add<Transform>(afterimage, {.position = transform.position,
                                             .scale = {girl_scale, girl_scale}});
        commands.add<Sprite>(afterimage,
                             {.texture = world.resource<GameAssets>().girl_silhouette,
                              .source = frame_source(animation_frame(player, elapsed)),
                              .tint = faded(afterimage_color, strongest_afterimage),
                              .layer = layer::afterimages,
                              .is_flipped_x = player.is_facing_left});
        commands.add<Afterimage>(afterimage);
        commands.add<Expiring>(afterimage,
                               {.remaining = afterimage_lifetime, .lifetime = afterimage_lifetime});
    }
}

void move_spirits(World& world)
{
    constexpr float sway_width = 40.0f;
    constexpr float sway_speed = 2.0f;

    const Time& time = world.resource<Time>();
    const auto elapsed = static_cast<float>(time.elapsed.count());
    for (auto [entity, spirit, transform] : world.view<const Spirit, Transform>())
    {
        transform.position.y += spirit.fall_speed * time.delta.count();
        transform.position.x =
            spirit.center_x + sway_width * std::sin(elapsed * sway_speed + spirit.phase);
        if (transform.position.y > ground_y)
        {
            world.resource<EventBus>().publish(SpiritLost{transform.position});
            world.commands().destroy(entity);
        }
    }
}

// The more spirits are caught, the more often and the faster new ones fall.
void spawn_spirits(World& world)
{
    constexpr Seconds slowest_interval{1.5f};
    constexpr Seconds fastest_interval{0.45f};
    constexpr Seconds interval_step{0.03f};
    constexpr float slowest_fall = 90.0f;
    constexpr float fastest_fall = 230.0f;
    constexpr float fall_step = 3.0f;
    constexpr float golden_fall_factor = 1.5f;
    constexpr float golden_chance = 0.12f;
    // How much the time to the next spirit varies around its middle value.
    constexpr float interval_variation = 0.35f;

    Game& game = world.resource<Game>();
    game.until_next_spirit -= world.resource<Time>().delta;
    if (game.is_over || game.until_next_spirit > Seconds::zero())
    {
        return;
    }

    const auto score = static_cast<float>(game.score);
    const Seconds interval = std::max(fastest_interval, slowest_interval - interval_step * score);
    const float fall_speed = std::min(fastest_fall, slowest_fall + fall_step * score);

    std::uniform_real_distribution<float> variation{1.0f - interval_variation,
                                                    1.0f + interval_variation};
    std::uniform_real_distribution<float> position{spawn_margin, scene_size.x - spawn_margin};
    std::uniform_real_distribution<float> phase{0.0f, 2.0f * pi};
    std::bernoulli_distribution golden{golden_chance};

    game.until_next_spirit = interval * variation(game.random);
    const float x = position(game.random);
    const bool is_golden = golden(game.random);

    const Color color = is_golden ? spirit_gold : spirit_blue;
    const float spirit_phase = phase(game.random);
    const Handle<ember::Texture> glow = world.resource<GameAssets>().glow;

    Commands& commands = world.commands();
    const Entity spirit = commands.create();
    commands.add<Transform>(
        spirit, {.position = {x, spawn_y},
                 .scale = scale_to(world.resource<Graphics>(), glow,
                                   {spirit_glow_diameter, spirit_glow_diameter})});
    commands.add<Spirit>(spirit,
                         {.center_x = x,
                          .phase = spirit_phase,
                          .fall_speed = is_golden ? fall_speed * golden_fall_factor : fall_speed,
                          .is_golden = is_golden});
    commands.add<Emitter>(spirit, flame_emitter(color));
    // The sprite is the glow around the spirit; queue_spirits() draws the flame itself.
    commands.add<Sprite>(spirit, {.texture = glow,
                                  .tint = faded(color, spirit_glow_alpha),
                                  .layer = layer::spirit_glow});
    commands.add<Pulse>(spirit, {spirit_glow_diameter, spirit_glow_pulse, spirit_glow_pulse_speed,
                                 spirit_phase});
    commands.add<Name>(spirit, {is_golden ? "golden spirit" : "spirit"});
}

void catch_spirits(World& world)
{
    for (auto [player_entity, player, player_transform] :
         world.view<const Player, const Transform>())
    {
        for (auto [entity, spirit, transform] : world.view<const Spirit, const Transform>())
        {
            if (ember::distance(player_transform.position, transform.position) < catch_distance)
            {
                world.resource<EventBus>().publish(
                    SpiritCaught{transform.position, spirit.is_golden});
                world.commands().destroy(entity);
            }
        }
    }
}

// Creates an entity that emits one burst of particles and then removes itself.
void spawn_burst(Commands& commands, Vec2 position, const Emitter& emitter)
{
    // The particles disappear with their emitter, so it lives a little longer than they.
    constexpr Seconds extra_time{0.2f};
    const Seconds lifetime = emitter.lifetime + extra_time;

    const Entity burst = commands.create();
    commands.add<Transform>(burst, {.position = position});
    commands.add<Emitter>(burst, emitter);
    commands.add<Expiring>(burst, {.remaining = lifetime, .lifetime = lifetime});
}

// Reacts to the spirits caught and lost in the previous frame. The systems that detect
// these moments do not need to know about score, lives, particles or sound; they only
// publish events.
void react_to_spirits(World& world)
{
    constexpr std::uint32_t burst_size = 60;
    constexpr std::uint32_t golden_burst_size = 140;
    constexpr Seconds score_lifetime{0.9f};
    constexpr Seconds shake_duration{0.3f};
    constexpr float chime_volume = 0.7f;
    constexpr float miss_volume = 0.8f;

    const EventBus& events = world.resource<EventBus>();
    const GameAssets& assets = world.resource<GameAssets>();
    Game& game = world.resource<Game>();
    Commands& commands = world.commands();

    for (const SpiritCaught& caught : events.read<SpiritCaught>())
    {
        if (game.is_over)
        {
            continue;
        }
        const int points = caught.is_golden ? golden_points : 1;
        game.score += points;
        game.best_score = std::max(game.best_score, game.score);

        spawn_burst(commands, caught.position,
                    caught.is_golden ? burst_emitter(spirit_gold, golden_burst_size)
                                     : burst_emitter(spirit_blue, burst_size));
        const Entity score = commands.create();
        commands.add<Transform>(score, {.position = caught.position});
        commands.add<FloatingScore>(score, {.points = points});
        commands.add<Expiring>(score, {.remaining = score_lifetime, .lifetime = score_lifetime});
        play(world, caught.is_golden ? assets.golden_chime : assets.chime, chime_volume);
    }

    for (const SpiritLost& lost : events.read<SpiritLost>())
    {
        spawn_burst(commands, lost.position, smoke_emitter());
        if (game.is_over)
        {
            continue;
        }
        --game.lives;
        game.shake_remaining = shake_duration;
        play(world, assets.miss, miss_volume);
        if (game.lives <= 0)
        {
            game.is_over = true;
        }
    }
}

void float_scores(World& world)
{
    constexpr float rise_speed = 60.0f;
    const float dt = world.resource<Time>().delta.count();
    for (auto [entity, score, transform] : world.view<const FloatingScore, Transform>())
    {
        transform.position.y -= rise_speed * dt;
    }
}

void remove_expired(World& world)
{
    const Seconds delta = world.resource<Time>().delta;
    for (auto [entity, expiring] : world.view<Expiring>())
    {
        expiring.remaining -= delta;
        if (expiring.remaining <= Seconds::zero())
        {
            world.commands().destroy(entity);
        }
    }
}

// Keeps the camera in step with the size of the window and with the shake of the screen, so
// the particles, which are drawn through the camera, move like the rest of the scene.
void update_camera(World& world)
{
    constexpr float shake_size = 7.0f;
    constexpr Seconds shake_duration{0.3f};

    Game& game = world.resource<Game>();
    game.shake_remaining =
        std::max(Seconds::zero(), game.shake_remaining - world.resource<Time>().delta);
    // The shake is strongest at its start and dies away.
    const float strength = shake_size * (game.shake_remaining / shake_duration);
    std::uniform_real_distribution<float> offset{-1.0f, 1.0f};
    game.shake_offset = Vec2{offset(game.random), offset(game.random)} * strength;

    const platform::View view = scene_view(world.resource<Window>().size(), game.shake_offset);
    for (auto [entity, camera] : world.view<ember::ecs::Camera>())
    {
        camera.position = view.target;
        camera.zoom = view.zoom;
    }
}

// ---------------------------------------------------------------------------------------
// Animation of the sprites. The render plugin draws them; these systems only change their
// components.
// ---------------------------------------------------------------------------------------

float elapsed_seconds(const World& world)
{
    return static_cast<float>(world.resource<Time>().elapsed.count());
}

void pulse_lights(World& world)
{
    const Graphics& graphics = world.resource<Graphics>();
    const float elapsed = elapsed_seconds(world);
    for (auto [entity, pulse, sprite, transform] : world.view<const Pulse, const Sprite, Transform>())
    {
        const float diameter =
            pulse.diameter + pulse.amplitude * std::sin(elapsed * pulse.speed + pulse.phase);
        transform.scale = scale_to(graphics, sprite.texture, {diameter, diameter});
    }
}

void drift_clouds(World& world)
{
    const float elapsed = elapsed_seconds(world);
    for (auto [entity, drift, transform] : world.view<const Drift, Transform>())
    {
        const float path = scene_size.x + drift.width;
        transform.position.x =
            std::fmod(drift.start_x + elapsed * drift.speed, path) - drift.width / 2.0f;
    }
}

// Moves the picture and the shadow of the girl to her body and picks the frame of her
// animation.
void show_girl(World& world)
{
    // While she stands, the girl moves up and down a little, as if breathing.
    constexpr float breath_speed = 3.0f;
    constexpr float breath_height = 2.0f;
    constexpr float highest_jump = 260.0f;
    constexpr float smallest_shadow = 0.45f;

    const Graphics& graphics = world.resource<Graphics>();
    const float elapsed = elapsed_seconds(world);
    for (auto [player_entity, player, body] : world.view<const Player, const Transform>())
    {
        const bool is_idle = player.is_on_ground && !player.is_running;
        const float breath = is_idle ? breath_height * std::sin(elapsed * breath_speed) : 0.0f;
        for (auto [entity, picture, transform, sprite] :
             world.view<const GirlPicture, Transform, Sprite>())
        {
            transform.position = body.position + Vec2{0.0f, breath};
            sprite.source = frame_source(animation_frame(player, elapsed));
            sprite.is_flipped_x = player.is_facing_left;
        }

        const float height =
            std::clamp((player_ground_y - body.position.y) / highest_jump, 0.0f, 1.0f);
        const float shadow_scale = std::lerp(1.0f, smallest_shadow, height);
        for (auto [entity, shadow, transform, sprite] :
             world.view<const GroundShadow, Transform, Sprite>())
        {
            transform.position = {body.position.x, ground_y + ground_shadow_offset};
            transform.scale =
                scale_to(graphics, sprite.texture, ground_shadow_size * shadow_scale);
            sprite.tint = faded(Color::white, ground_shadow_alpha * shadow_scale);
        }
    }
}

void fade_afterimages(World& world)
{
    for (auto [entity, afterimage, expiring, sprite] :
         world.view<const Afterimage, const Expiring, Sprite>())
    {
        sprite.tint = faded(afterimage_color,
                            strongest_afterimage * (expiring.remaining / expiring.lifetime));
    }
}

// ---------------------------------------------------------------------------------------
// Shapes of the scene. The render system clears its shape queue after every frame, so these
// systems add the shapes again every frame.
// ---------------------------------------------------------------------------------------

void add_rect(ShapeQueue& shapes, Rect rect, Color color, int layer)
{
    shapes.add(Shape{RectShape{rect}, color, layer});
}

void queue_stars(ShapeQueue& shapes, float elapsed)
{
    // The same stars every frame: the generator starts from the same seed. Each star
    // twinkles at its own speed.
    constexpr int star_count = 90;
    constexpr float lowest_star = 0.62f;
    constexpr float dimmest = 0.25f;
    constexpr Color star_color{255, 240, 250, 255};
    std::minstd_rand random{7};
    std::uniform_real_distribution<float> x{0.0f, scene_size.x};
    std::uniform_real_distribution<float> y{0.0f, ground_y * lowest_star};
    std::uniform_real_distribution<float> size{1.0f, 3.0f};
    std::uniform_real_distribution<float> speed{0.6f, 2.4f};
    for (int star = 0; star < star_count; ++star)
    {
        const Vec2 position{x(random), y(random)};
        const float star_size = size(random);
        const float twinkle = (std::sin(elapsed * speed(random) + position.x) + 1.0f) / 2.0f;
        add_rect(shapes, {.position = position, .size = {star_size, star_size}},
                 faded(star_color, std::lerp(dimmest, 1.0f, twinkle)), layer::stars);
    }
}

// A torii, the gate of a shrine: two pillars, two beams and a dark roof.
void queue_gate(ShapeQueue& shapes)
{
    constexpr float center_x = 210.0f;
    constexpr float pillar_width = 22.0f;
    constexpr float pillar_height = 230.0f;
    constexpr float pillar_distance = 150.0f;
    constexpr Vec2 roof{300.0f, 10.0f};
    constexpr Vec2 top_beam{270.0f, 22.0f};
    constexpr Vec2 lower_beam{200.0f, 16.0f};
    constexpr float lower_beam_drop = 56.0f;
    constexpr Vec2 tablet{26.0f, 34.0f};
    constexpr Vec2 foot{34.0f, 14.0f};
    constexpr float shadow_width = 7.0f;
    constexpr Color red{176, 30, 52, 255};
    constexpr Color red_shadow{104, 16, 40, 255};
    constexpr Color dark{30, 12, 34, 255};

    const float top = ground_y - pillar_height;
    const auto centered_rect = [](float x, float y, Vec2 size)
    {
        return Rect{.position = {x - size.x / 2.0f, y}, .size = size};
    };
    const auto add = [&shapes](Rect rect, Color color)
    {
        add_rect(shapes, rect, color, layer::gate);
    };

    for (const float side : {-1.0f, 1.0f})
    {
        const float x = center_x + side * pillar_distance / 2.0f;
        add(centered_rect(x, top, {pillar_width, pillar_height}), red);
        add({.position = {x + pillar_width / 2.0f - shadow_width, top},
             .size = {shadow_width, pillar_height}},
            red_shadow);
        add(centered_rect(x, ground_y - foot.y, foot), dark);
    }
    add(centered_rect(center_x, top - top_beam.y, top_beam), red);
    add(centered_rect(center_x, top - top_beam.y - roof.y, roof), dark);
    add(centered_rect(center_x, top + lower_beam_drop, lower_beam), red);
    add(centered_rect(center_x, top + lower_beam_drop + lower_beam.y - 2.0f, {lower_beam.x, 4.0f}),
        red_shadow);
    add(centered_rect(center_x, top + lower_beam_drop / 2.0f - tablet.y / 2.0f, tablet), dark);
}

// Paper lanterns on posts. Their light is a sprite between the posts and the lanterns.
void queue_lanterns(ShapeQueue& shapes)
{
    constexpr Vec2 body{24.0f, 32.0f};
    constexpr Vec2 light{10.0f, 24.0f};
    constexpr Vec2 cap{16.0f, 5.0f};
    constexpr float post_width = 4.0f;
    constexpr Color paper{255, 112, 64, 255};
    constexpr Color flame{255, 214, 150, 255};
    constexpr Color wood{34, 18, 40, 255};

    for (const float x : lantern_positions)
    {
        const Vec2 center{x, lantern_y};
        add_rect(shapes,
                 {.position = {x - post_width / 2.0f, lantern_y},
                  .size = {post_width, ground_y - lantern_y}},
                 wood, layer::lantern_posts);
        add_rect(shapes, {.position = center - body / 2.0f, .size = body}, paper, layer::lanterns);
        add_rect(shapes, {.position = center - light / 2.0f, .size = light}, flame,
                 layer::lanterns);
        add_rect(shapes,
                 {.position = {x - cap.x / 2.0f, lantern_y - body.y / 2.0f - cap.y}, .size = cap},
                 wood, layer::lanterns);
        add_rect(shapes, {.position = {x - cap.x / 2.0f, lantern_y + body.y / 2.0f}, .size = cap},
                 wood, layer::lanterns);
    }
}

// A cherry tree in bloom: a trunk with branches and a crown of blossom made of many circles.
void queue_tree(ShapeQueue& shapes)
{
    constexpr Vec2 root{835.0f, ground_y};
    constexpr Vec2 fork{828.0f, 330.0f};
    constexpr std::array<Vec2, 4> branch_ends{Vec2{740.0f, 250.0f}, Vec2{800.0f, 200.0f},
                                              Vec2{870.0f, 210.0f}, Vec2{925.0f, 270.0f}};
    constexpr float trunk_width = 26.0f;
    constexpr float branch_width = 10.0f;
    constexpr Color bark{58, 34, 48, 255};
    constexpr Color bark_shadow{38, 22, 36, 255};
    constexpr float shadow_offset = 7.0f;

    shapes.add(Shape{LineShape{root, fork, trunk_width}, bark, layer::tree});
    shapes.add(Shape{LineShape{root + Vec2{shadow_offset, 0.0f}, fork + Vec2{shadow_offset, 0.0f},
                               trunk_width / 2.0f},
                     bark_shadow, layer::tree});
    for (const Vec2 end : branch_ends)
    {
        shapes.add(Shape{LineShape{fork, end, branch_width}, bark, layer::tree});
    }

    // The blossom is drawn in three layers from dark to light, which gives the crown depth.
    // The same generator seed gives the same crown every frame.
    struct BlossomLayer
    {
        Color color{};
        int count = 0;
        float min_radius = 0.0f;
        float max_radius = 0.0f;
    };
    constexpr std::array<BlossomLayer, 3> layers{
        BlossomLayer{{176, 70, 130, 255}, 26, 30.0f, 46.0f},
        BlossomLayer{{238, 130, 176, 255}, 30, 20.0f, 34.0f},
        BlossomLayer{{255, 198, 220, 255}, 26, 8.0f, 18.0f},
    };
    constexpr Vec2 crown_center{830.0f, 215.0f};
    constexpr Vec2 crown_half_size{125.0f, 80.0f};

    std::minstd_rand random{11};
    std::uniform_real_distribution<float> angle{0.0f, 2.0f * pi};
    std::uniform_real_distribution<float> unit{0.0f, 1.0f};
    for (const BlossomLayer& blossom_layer : layers)
    {
        std::uniform_real_distribution<float> radius{blossom_layer.min_radius,
                                                     blossom_layer.max_radius};
        for (int blossom = 0; blossom < blossom_layer.count; ++blossom)
        {
            // The square root spreads the points evenly over the ellipse instead of
            // crowding them in the middle.
            const float distance = std::sqrt(unit(random));
            const float direction = angle(random);
            const Vec2 offset{std::cos(direction) * crown_half_size.x * distance,
                              std::sin(direction) * crown_half_size.y * distance};
            shapes.add(Shape{CircleShape{crown_center + offset, radius(random)},
                             blossom_layer.color, layer::tree});
        }
    }
}

void queue_ground(ShapeQueue& shapes)
{
    constexpr Color ground_color{16, 9, 28, 255};
    constexpr Color edge_color{92, 40, 96, 255};
    constexpr float edge_height = 3.0f;
    constexpr Color fallen_petal{255, 170, 200, 255};
    constexpr int fallen_petal_count = 70;

    add_rect(shapes,
             {.position = {0.0f, ground_y}, .size = {scene_size.x, scene_size.y - ground_y}},
             ground_color, layer::ground);
    add_rect(shapes, {.position = {0.0f, ground_y}, .size = {scene_size.x, edge_height}},
             edge_color, layer::ground);

    // Petals that have already fallen lie on the ground; the ones further down are fainter.
    std::minstd_rand random{23};
    std::uniform_real_distribution<float> x{0.0f, scene_size.x};
    std::uniform_real_distribution<float> depth{0.0f, 1.0f};
    std::uniform_real_distribution<float> size{2.0f, 5.0f};
    for (int petal = 0; petal < fallen_petal_count; ++petal)
    {
        const float petal_depth = depth(random);
        const float petal_size = size(random);
        add_rect(shapes,
                 {.position = {x(random),
                               ground_y + edge_height + petal_depth * (scene_size.y - ground_y)},
                  .size = {petal_size, petal_size / 2.0f}},
                 faded(fallen_petal, 1.0f - petal_depth), layer::ground);
    }
}

void queue_scenery(World& world)
{
    ShapeQueue& shapes = world.resource<ShapeQueue>();
    queue_stars(shapes, elapsed_seconds(world));
    queue_gate(shapes);
    queue_lanterns(shapes);
    queue_tree(shapes);
    queue_ground(shapes);
}

// The flame of a spirit, in front of its glow, which is the sprite of the spirit.
void queue_spirits(World& world)
{
    ShapeQueue& shapes = world.resource<ShapeQueue>();
    for (auto [entity, spirit, transform] : world.view<const Spirit, const Transform>())
    {
        const Color color = spirit.is_golden ? spirit_gold : spirit_blue;
        shapes.add(Shape{CircleShape{transform.position, spirit_radius}, color, layer::spirits});
        shapes.add(Shape{CircleShape{transform.position, spirit_radius / 2.0f}, Color::white,
                         layer::spirits});
    }
}

// ---------------------------------------------------------------------------------------
// The HUD. The render system has no text, so the HUD is drawn with the graphics service, on
// top of the world and the particles.
// ---------------------------------------------------------------------------------------

// Draws a whole texture with its center at a point, stretched to a size.
void draw_image(Graphics& graphics, Handle<ember::Texture> texture, Vec2 center, Vec2 size,
                Color tint = Color::white)
{
    graphics.draw_texture(
        texture, {.position = center, .scale = scale_to(graphics, texture, size), .tint = tint});
}

// Text with a dark copy behind it, which keeps it readable on any background.
void draw_label(Graphics& graphics, std::string_view text, Vec2 position, float size, Color color)
{
    constexpr Vec2 shadow_offset{2.0f, 2.0f};
    Color shadow = text_shadow;
    shadow.a = static_cast<std::uint8_t>(static_cast<float>(shadow.a) *
                                         static_cast<float>(color.a) / opaque);
    graphics.draw_text(text, position + shadow_offset, size, shadow);
    graphics.draw_text(text, position, size, color);
}

void draw_centered_label(Graphics& graphics, std::string_view text, float y, float size,
                         Color color)
{
    const float width = graphics.measure_text(text, size).x;
    draw_label(graphics, text, {(scene_size.x - width) / 2.0f, y}, size, color);
}

void draw_game_over(Graphics& graphics, const Game& game)
{
    constexpr Color veil{12, 4, 26, 170};
    constexpr float title_y = 170.0f;
    constexpr float title_size = 70.0f;
    constexpr float score_y = 262.0f;
    constexpr float score_size = 30.0f;
    constexpr float hint_y = 320.0f;
    constexpr float hint_size = 22.0f;

    graphics.draw_rect({.position = {}, .size = scene_size}, veil);
    draw_centered_label(graphics, "GAME OVER", title_y, title_size, text_color);
    draw_centered_label(graphics,
                        std::format("SPIRITS  {}      BEST  {}", game.score, game.best_score),
                        score_y, score_size, spirit_gold);
    draw_centered_label(graphics, "ENTER  play again", hint_y, hint_size, dim_text_color);
}

// Bars over the area beside or above and below the scene, when the window has other
// proportions than the scene. Without them, petals would be seen outside the scene.
void draw_bars(Graphics& graphics, Vec2 window_size, float zoom)
{
    const Vec2 margin = (window_size - scene_size * zoom) / 2.0f;
    if (margin.x > 0.0f)
    {
        graphics.draw_rect({.position = {}, .size = {margin.x, window_size.y}}, bar_color);
        graphics.draw_rect(
            {.position = {window_size.x - margin.x, 0.0f}, .size = {margin.x, window_size.y}},
            bar_color);
    }
    if (margin.y > 0.0f)
    {
        graphics.draw_rect({.position = {}, .size = {window_size.x, margin.y}}, bar_color);
        graphics.draw_rect(
            {.position = {0.0f, window_size.y - margin.y}, .size = {window_size.x, margin.y}},
            bar_color);
    }
}

// Drawn after the particles, so the text stays readable. It does not shake with the scene.
void draw_hud(World& world)
{
    constexpr Vec2 score_position{24.0f, 18.0f};
    constexpr float score_size = 30.0f;
    constexpr Vec2 best_position{24.0f, 54.0f};
    constexpr float best_size = 20.0f;
    constexpr Vec2 hint_position{24.0f, 502.0f};
    constexpr float hint_size = 20.0f;
    constexpr Vec2 heart_size{35.0f, 30.0f};
    constexpr float heart_spacing = 44.0f;
    constexpr Vec2 last_heart{914.0f, 36.0f};
    constexpr Color full_heart{255, 92, 150, 255};
    constexpr Color empty_heart{74, 50, 92, 255};
    constexpr float floating_score_size = 26.0f;

    Graphics& graphics = world.resource<Graphics>();
    const GameAssets& assets = world.resource<GameAssets>();
    const Game& game = world.resource<Game>();
    const Vec2 window_size = world.resource<Window>().size();
    const platform::View view = scene_view(window_size);
    const World& const_world = world;

    graphics.begin_view(view);
    draw_image(graphics, assets.vignette, scene_size / 2.0f, scene_size);

    for (auto [entity, score, transform, expiring] :
         const_world.view<FloatingScore, Transform, Expiring>())
    {
        draw_label(graphics, std::format("+{}", score.points), transform.position,
                   floating_score_size,
                   faded(score.points > 1 ? spirit_gold : text_color,
                         expiring.remaining / expiring.lifetime));
    }

    draw_label(graphics, std::format("SPIRITS  {}", game.score), score_position, score_size,
               text_color);
    draw_label(graphics, std::format("BEST  {}", game.best_score), best_position, best_size,
               dim_text_color);
    for (int life = 0; life < max_lives; ++life)
    {
        // Lives are lost from the left, so the hearts on the right are the ones still full.
        const bool is_full = life < game.lives;
        const float x = last_heart.x - heart_spacing * static_cast<float>(life);
        draw_image(graphics, assets.heart, {x, last_heart.y}, heart_size,
                   is_full ? full_heart : empty_heart);
    }
    draw_label(graphics, "A / D  move    SPACE  jump    SHIFT  dash    M  music    ESC  quit",
               hint_position, hint_size, dim_text_color);

    if (game.is_over)
    {
        draw_game_over(graphics, game);
    }
    graphics.end_view();

    draw_bars(graphics, window_size, view.zoom);
}

} // namespace

int main()
{
    // Music is decoded from these bytes while it plays, so they are created before the
    // application and outlive its audio service.
    const std::vector<std::byte> music = yozakura::music_wav();

    Application app;
    register_components(app.world().resource<ember::ecs::ComponentRegistry>());
    app.add_plugin(platform::PlatformPlugin{.settings = {.window = {.title = "Yozakura",
                                                                    .width = window_width,
                                                                    .height = window_height,
                                                                    .is_resizable = true},
                                                         .clear_color = clear_color}});
    // Without a window there is nothing to play on; the plugin has already logged the reason.
    if (!app.is_running())
    {
        return 1;
    }

    app.add_system(Stage::Startup, "start_game",
                   [&music](World& world)
                   {
                       bind_keys(world.resource<Input>());
                       world.insert_resource(load_assets(world, music));
                       world.insert_resource(Game{});
                       create_scene(world);
                   });
    app.add_system(Stage::PreUpdate, "find_ground", find_ground);
    app.add_system(Stage::PreUpdate, "handle_keys", handle_keys);
    // Gravity, the ground and the walls move the girl; the keys only set her velocity.
    app.add_plugin(physics::PhysicsPlugin{.settings = {.gravity = {0.0f, gravity}}});
    app.add_system(Stage::Update, "leave_afterimages", leave_afterimages);
    app.add_system(Stage::Update, "move_spirits", move_spirits);
    app.add_system(Stage::Update, "spawn_spirits", spawn_spirits);
    app.add_system(Stage::Update, "catch_spirits", catch_spirits);
    app.add_system(Stage::Update, "react_to_spirits", react_to_spirits);
    app.add_system(Stage::Update, "float_scores", float_scores);
    app.add_system(Stage::Update, "remove_expired", remove_expired);
    app.add_system(Stage::PostUpdate, "update_camera", update_camera);
    app.add_system(Stage::PostUpdate, "pulse_lights", pulse_lights);
    app.add_system(Stage::PostUpdate, "drift_clouds", drift_clouds);
    app.add_system(Stage::PostUpdate, "show_girl", show_girl);
    app.add_system(Stage::PostUpdate, "fade_afterimages", fade_afterimages);
    app.add_system(Stage::PostUpdate, "queue_scenery", queue_scenery);
    app.add_system(Stage::PostUpdate, "queue_spirits", queue_spirits);

    // The order of the systems in Stage::Render is the drawing order: the sprites and shapes
    // of the scene, particles, the HUD and, in debug builds, the debug overlay.
    app.add_plugin(ember::render::RenderPlugin{});
    app.add_plugin(ember::particles::ParticlePlugin{});
    app.add_system(Stage::Render, "draw_hud", draw_hud);
#if EMBER_DEBUG
    app.add_plugin(ember::debug::DebugPlugin{});
#endif

    app.run();
    return 0;
}
