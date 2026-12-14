#include <catch_amalgamated.hpp>

import ember.common;
import ember.ecs;
import std;

using ember::ecs::ComponentField;
using ember::ecs::ComponentInfo;
using ember::ecs::ComponentRegistry;
using ember::ecs::Entity;
using ember::ecs::World;

namespace
{

enum class Mood
{
    Calm,
    Angry
};

struct Enemy
{
    std::string kind{};
    int health = 0;
    bool is_boss = false;
    Mood mood = Mood::Calm;
    ember::Vec2 target{};
};

struct Marker
{
};

std::vector<std::string_view> names_of(std::span<const ComponentInfo> components)
{
    std::vector<std::string_view> names{};
    for (const ComponentInfo& component : components)
    {
        names.push_back(component.name);
    }
    return names;
}

std::vector<std::pair<std::string_view, std::string>>
pairs_of(const std::vector<ComponentField>& fields)
{
    std::vector<std::pair<std::string_view, std::string>> pairs{};
    for (const ComponentField& field : fields)
    {
        pairs.emplace_back(field.name, field.value);
    }
    return pairs;
}

} // namespace

TEST_CASE("a new registry has the engine components")
{
    const ComponentRegistry registry{};

    CHECK(names_of(registry.components()) ==
          std::vector<std::string_view>{"Name", "Transform", "Velocity", "RigidBody", "Collider",
                                        "Sprite", "Camera", "Emitter"});
}

TEST_CASE("registered components are added after the engine components")
{
    ComponentRegistry registry{};

    registry.register_component<Enemy>();

    CHECK(registry.components().back().name == "Enemy");
}

TEST_CASE("registering a component again does nothing")
{
    ComponentRegistry registry{};
    registry.register_component<Enemy>();
    const std::size_t count = registry.components().size();

    registry.register_component<Enemy>();
    registry.register_component<ember::ecs::Transform>();

    CHECK(registry.components().size() == count);
}

TEST_CASE("components are found by name")
{
    ComponentRegistry registry{};
    registry.register_component<Enemy>();

    REQUIRE(registry.find("Enemy") != nullptr);
    CHECK(registry.find("Enemy")->name == "Enemy");
    CHECK(registry.find("Transform") != nullptr);
    CHECK(registry.find("Tree") == nullptr);
}

TEST_CASE("has tells whether an entity has the component")
{
    ComponentRegistry registry{};
    registry.register_component<Enemy>();
    World world{};
    const Entity enemy = world.create();
    world.add<Enemy>(enemy);
    const Entity other = world.create();
    const ComponentInfo& info = *registry.find("Enemy");

    CHECK(info.has(world, enemy));
    CHECK_FALSE(info.has(world, other));
    world.destroy(enemy);
    CHECK_FALSE(info.has(world, enemy));
}

TEST_CASE("fields are listed with their names and values in declaration order")
{
    ComponentRegistry registry{};
    registry.register_component<Enemy>();
    World world{};
    const Entity entity = world.create();
    world.add<Enemy>(entity, {.kind = "slime",
                              .health = 30,
                              .is_boss = true,
                              .mood = Mood::Angry,
                              .target = {1.5f, -2.0f}});

    const std::vector<ComponentField> fields = registry.find("Enemy")->fields(world, entity);

    CHECK(pairs_of(fields) == std::vector<std::pair<std::string_view, std::string>>{
                                  {"kind", "slime"},
                                  {"health", "30"},
                                  {"is_boss", "true"},
                                  {"mood", "Angry"},
                                  {"target", "{x: 1.5, y: -2}"},
                              });
}

TEST_CASE("fields of engine components are listed")
{
    const ComponentRegistry registry{};
    World world{};
    const Entity entity = world.create();
    world.add<ember::ecs::Transform>(entity, {.position = {3.0f, 4.0f}});

    const std::vector<ComponentField> fields = registry.find("Transform")->fields(world, entity);

    CHECK(pairs_of(fields) == std::vector<std::pair<std::string_view, std::string>>{
                                  {"position", "{x: 3, y: 4}"},
                                  {"rotation", "0"},
                                  {"scale", "{x: 1, y: 1}"},
                              });
}

TEST_CASE("a value that is no enumerator is written as a number")
{
    ComponentRegistry registry{};
    registry.register_component<Enemy>();
    World world{};
    const Entity entity = world.create();
    world.add<Enemy>(entity, {.mood = static_cast<Mood>(7)});

    const std::vector<ComponentField> fields = registry.find("Enemy")->fields(world, entity);

    REQUIRE(fields.size() == 5);
    CHECK(fields[3].value == "7");
}

TEST_CASE("an entity without the component has no fields")
{
    ComponentRegistry registry{};
    registry.register_component<Enemy>();
    registry.register_component<Marker>();
    World world{};
    const Entity entity = world.create();
    world.add<Marker>(entity);

    CHECK(registry.find("Enemy")->fields(world, entity).empty());
    CHECK(registry.find("Marker")->fields(world, entity).empty());
}
