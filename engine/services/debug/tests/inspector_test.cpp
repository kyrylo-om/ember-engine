#include <catch_amalgamated.hpp>

import ember.debug;
import ember.ecs;
import std;

using ember::debug::find_entities;
using ember::debug::inspect;
using ember::debug::named_entities;
using ember::ecs::Entity;
using ember::ecs::Name;
using ember::ecs::World;

TEST_CASE("named entities are listed sorted by name")
{
    World world{};
    const Entity second = world.create();
    world.add<Name>(second, {"tree"});
    const Entity first = world.create();
    world.add<Name>(first, {"player"});
    world.create();

    CHECK(named_entities(world) == std::vector{first, second});
}

TEST_CASE("entities are found by their name")
{
    World world{};
    const Entity player = world.create();
    world.add<Name>(player, {"player"});
    const Entity tree = world.create();
    world.add<Name>(tree, {"tree"});

    CHECK(find_entities(world, "player") == std::vector{player});
    CHECK(find_entities(world, "rock").empty());
}

TEST_CASE("the summary lists the name and the engine components of an entity")
{
    World world{};
    const Entity player = world.create();
    world.add<Name>(player, {"player"});
    world.add<ember::ecs::Transform>(player);
    world.add<ember::ecs::Sprite>(player);

    const std::optional summary = inspect(world, player);

    REQUIRE(summary.has_value());
    CHECK(summary->entity == player);
    CHECK(summary->name == "player");
    CHECK(summary->components == std::vector<std::string_view>{"Name", "Transform", "Sprite"});
}

TEST_CASE("a destroyed entity cannot be inspected")
{
    World world{};
    const Entity entity = world.create();
    world.destroy(entity);

    CHECK_FALSE(inspect(world, entity).has_value());
}
