// The smallest complete game: a ball that the arrow keys or WASD move around the window.
// The documentation site builds its "Your first game" tutorial from this file, part by part.
//
// Controls: arrow keys or WASD move, Escape quits.

import ember.common;
import ember.core;
import ember.ecs;
import ember.platform;
import ember.render;
import std;

namespace
{

using ember::Color;
using ember::Vec2;
using ember::core::Stage;
using ember::ecs::Transform;
using ember::ecs::Velocity;
using ember::ecs::World;
using ember::platform::Input;
using ember::platform::Key;

/// Marks the entity that the keys move.
struct Player
{
    /// Speed in world units per second.
    float speed = 300.0f;
};

/// Draws its entity as a filled circle.
struct Ball
{
    /// Radius in world units.
    float radius = 24.0f;
    /// Fill color.
    Color color{242, 89, 18, 255};
};

void create_player(World& world)
{
    Input& input = world.resource<Input>();
    input.bind("left", Key::A);
    input.bind("left", Key::Left);
    input.bind("right", Key::D);
    input.bind("right", Key::Right);
    input.bind("up", Key::W);
    input.bind("up", Key::Up);
    input.bind("down", Key::S);
    input.bind("down", Key::Down);
    input.bind("quit", Key::Escape);

    const ember::ecs::Entity player = world.create();
    world.add<Transform>(player);
    world.add<Velocity>(player);
    world.add<Player>(player);
    world.add<Ball>(player);
}

void steer_player(World& world)
{
    const Input& input = world.resource<Input>();
    const Vec2 direction{input.axis("left", "right"), input.axis("up", "down")};
    for (auto [entity, player, velocity] : world.view<const Player, Velocity>())
    {
        velocity.value = direction * player.speed;
    }
    if (input.is_action_pressed("quit"))
    {
        world.resource<ember::core::EventBus>().publish(ember::core::ExitRequested{});
    }
}

void move_entities(World& world)
{
    const float dt = world.resource<ember::core::Time>().delta.count();
    for (auto [entity, velocity, transform] : world.view<const Velocity, Transform>())
    {
        transform.position += velocity.value * dt;
        transform.rotation += velocity.angular * dt;
    }
}

void draw_balls(World& world)
{
    ember::render::ShapeQueue& shapes = world.resource<ember::render::ShapeQueue>();
    for (auto [entity, ball, transform] : world.view<const Ball, const Transform>())
    {
        shapes.add({.geometry = ember::render::CircleShape{.center = transform.position,
                                                           .radius = ball.radius},
                    .color = ball.color});
    }
}

} // namespace

int main()
{
    ember::core::Application app;
    app.add_plugin(ember::platform::PlatformPlugin{
        .settings = {.window = {.title = "Hello, Ember"}, .clear_color = {33, 24, 50, 255}}});
    // Without a window there is nothing to play on; the plugin has already logged the reason.
    if (!app.is_running())
    {
        return 1;
    }
    app.add_plugin(ember::render::RenderPlugin{});

    app.add_system(Stage::Startup, "create_player", create_player);
    app.add_system(Stage::Update, "steer_player", steer_player);
    app.add_system(Stage::Update, "move_entities", move_entities);
    app.add_system(Stage::PostUpdate, "draw_balls", draw_balls);

    app.run();
    return 0;
}
