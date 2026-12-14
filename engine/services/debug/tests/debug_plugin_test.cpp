#include <catch_amalgamated.hpp>

import ember.core;
import ember.debug;
import ember.ecs;
import std;

using ember::core::Application;
using ember::debug::Console;
using ember::debug::DebugPlugin;
using ember::ecs::Entity;
using ember::ecs::World;

namespace
{

struct Score
{
    int points = 0;
};

// The terminal is not read, so the tests do not wait for standard input.
constexpr DebugPlugin debug_plugin{.settings = {.is_terminal_enabled = false}};

} // namespace

TEST_CASE("inspect lists the components of an entity with their fields")
{
    Application app{ember::core::ApplicationConfig{}};
    app.add_plugin(debug_plugin);
    World& world = app.world();
    world.resource<ember::ecs::ComponentRegistry>().register_component<Score>();
    const Entity player = world.create();
    world.add<ember::ecs::Name>(player, {"player"});
    world.add<Score>(player, {.points = 7});

    const auto result = world.resource<Console>().execute(world, "inspect player");

    REQUIRE(result.has_value());
    CHECK(*result == "player\n  Name\n    value: player\n  Score\n    points: 7");
}

TEST_CASE("inspect reports an unknown name")
{
    Application app{ember::core::ApplicationConfig{}};
    app.add_plugin(debug_plugin);
    World& world = app.world();

    const auto result = world.resource<Console>().execute(world, "inspect nobody");

    REQUIRE_FALSE(result.has_value());
    CHECK(result.error() == "no entity named 'nobody'");
}
