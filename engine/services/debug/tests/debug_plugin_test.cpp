#include <catch_amalgamated.hpp>

import ember.core;
import ember.debug;
import ember.ecs;
import std;

using ember::core::Application;
using ember::debug::Console;
using ember::debug::DebugOverlay;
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

TEST_CASE("the plugin applies the UI scale of the settings")
{
    Application app{ember::core::ApplicationConfig{}};
    app.add_plugin(DebugPlugin{.settings = {.is_terminal_enabled = false, .ui_scale = 2.0f}});

    CHECK(app.world().resource<DebugOverlay>().ui_scale() == 2.0f);
}

TEST_CASE("ui_scale shows and sets the scale of the overlay")
{
    Application app{ember::core::ApplicationConfig{}};
    app.add_plugin(debug_plugin);
    World& world = app.world();
    auto& console = world.resource<Console>();

    REQUIRE(console.execute(world, "ui_scale 1.5").has_value());

    const auto result = console.execute(world, "ui_scale");
    REQUIRE(result.has_value());
    CHECK(*result == "1.5");
}

TEST_CASE("ui_scale rejects a factor that is not a positive number")
{
    Application app{ember::core::ApplicationConfig{}};
    app.add_plugin(debug_plugin);
    World& world = app.world();
    auto& console = world.resource<Console>();

    CHECK_FALSE(console.execute(world, "ui_scale big").has_value());
    CHECK_FALSE(console.execute(world, "ui_scale 0").has_value());
    CHECK_FALSE(console.execute(world, "ui_scale 2x").has_value());
    CHECK(world.resource<DebugOverlay>().ui_scale() == 1.0f);
}
