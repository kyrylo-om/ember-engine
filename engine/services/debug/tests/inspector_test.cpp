#include <catch_amalgamated.hpp>

import ember.common;
import ember.debug;
import ember.ecs;
import std;

using ember::debug::apply_edit;
using ember::debug::EntitySummary;
using ember::debug::find_entities;
using ember::debug::format_value;
using ember::debug::inspect;
using ember::debug::named_entities;
using ember::ecs::ComponentField;
using ember::ecs::ComponentRegistry;
using ember::ecs::Entity;
using ember::ecs::Name;
using ember::ecs::World;

namespace
{

struct Score
{
    int points = 0;
};

std::vector<std::string_view> component_names(const EntitySummary& summary)
{
    std::vector<std::string_view> names{};
    for (const auto& component : summary.components)
    {
        names.push_back(component.name);
    }
    return names;
}

} // namespace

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
    CHECK(component_names(*summary) ==
          std::vector<std::string_view>{"Name", "Transform", "Sprite"});
}

TEST_CASE("the summary lists the fields of every component with their values")
{
    World world{};
    const Entity player = world.create();
    world.add<ember::ecs::RigidBody>(player, {.type = ember::ecs::BodyType::Static, .mass = 2.5f});

    const std::optional summary = inspect(world, player);

    REQUIRE(summary.has_value());
    REQUIRE(summary->components.size() == 1);
    const std::vector<ComponentField>& fields = summary->components.front().fields;
    REQUIRE(fields.size() == 6);
    CHECK(fields[0].name == "type");
    CHECK(fields[0].value == "Static");
    CHECK(fields[1].name == "mass");
    CHECK(fields[1].value == "2.5");
}

TEST_CASE("components registered in the world are listed")
{
    World world{};
    world.insert_resource(ComponentRegistry{}).register_component<Score>();
    const Entity player = world.create();
    world.add<Score>(player, {.points = 42});

    const std::optional summary = inspect(world, player);

    REQUIRE(summary.has_value());
    REQUIRE(summary->components.size() == 1);
    CHECK(summary->components.front().name == "Score");
    REQUIRE(summary->components.front().fields.size() == 1);
    CHECK(summary->components.front().fields.front().value == "42");
}

TEST_CASE("components that are not registered are not listed")
{
    World world{};
    world.insert_resource(ComponentRegistry{});
    const Entity player = world.create();
    world.add<Name>(player, {"player"});
    world.add<Score>(player);

    const std::optional summary = inspect(world, player);

    REQUIRE(summary.has_value());
    CHECK(component_names(*summary) == std::vector<std::string_view>{"Name"});
}

TEST_CASE("a destroyed entity cannot be inspected")
{
    World world{};
    const Entity entity = world.create();
    world.destroy(entity);

    CHECK_FALSE(inspect(world, entity).has_value());
}

TEST_CASE("numbers are written with a fixed number of decimals")
{
    CHECK(format_value({.number = 480.00003}) == "480.00");
    CHECK(format_value({.number = 412.0}) == "412.00");
    CHECK(format_value({.number = -2.456}) == "-2.46");
    CHECK(format_value({.number = 0.5, .unit = "s"}) == "0.50s");
    CHECK(format_value({.number = -0.0}) == "0.00");
}

TEST_CASE("tiny and huge numbers stay readable")
{
    CHECK(format_value({.number = 0.0004}) == "0.0004");
    CHECK(format_value({.number = 2.5e12}) == "2.50e+12");
}

TEST_CASE("values that are not numbers are written as they are")
{
    CHECK(format_value({.value = "Dynamic"}) == "Dynamic");
}

TEST_CASE("an edit changes one field of a component of the game")
{
    World world{};
    world.insert_resource(ComponentRegistry{}).register_component<Score>();
    const Entity player = world.create();
    world.add<Score>(player, {.points = 1});

    CHECK(
        apply_edit(
            world,
            {.entity = player, .component = "Score", .path = "points", .value = ember::Json{42.0}})
            .has_value());

    CHECK(world.get<Score>(player).points == 42);
}

TEST_CASE("an edit of a missing component or entity is refused")
{
    World world{};
    const Entity entity = world.create();
    const ember::debug::FieldEdit edit{
        .entity = entity, .component = "Transform", .path = "rotation", .value = ember::Json{1.0}};

    CHECK_FALSE(apply_edit(world, edit).has_value());
    world.destroy(entity);
    CHECK_FALSE(apply_edit(world, edit).has_value());
}

TEST_CASE("an edit that the physics cannot simulate is refused")
{
    World world{};
    const Entity box = world.create();
    world.add<ember::ecs::RigidBody>(box, {.mass = 2.0f});
    world.add<ember::ecs::Collider>(box, {.size = {10.0f, 20.0f}});

    CHECK_FALSE(
        apply_edit(
            world,
            {.entity = box, .component = "RigidBody", .path = "mass", .value = ember::Json{0.0}})
            .has_value());
    CHECK_FALSE(
        apply_edit(
            world,
            {.entity = box, .component = "Collider", .path = "size.x", .value = ember::Json{-1.0}})
            .has_value());
    CHECK_FALSE(apply_edit(world, {.entity = box,
                                   .component = "Collider",
                                   .path = "shape",
                                   .value = ember::Json{"Circle"}})
                    .has_value());

    CHECK(world.get<ember::ecs::RigidBody>(box).mass == 2.0f);
    CHECK(world.get<ember::ecs::Collider>(box) == ember::ecs::Collider{.size = {10.0f, 20.0f}});
}
