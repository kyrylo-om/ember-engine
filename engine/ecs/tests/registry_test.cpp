#include <catch_amalgamated.hpp>

import ember.common;
import ember.ecs;
import std;

using ember::ecs::ComponentField;
using ember::ecs::ComponentInfo;
using ember::ecs::ComponentRegistry;
using ember::ecs::Entity;
using ember::ecs::FieldKind;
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

struct Walker
{
    float speed = 0.0f;
    std::chrono::duration<float> rest{};
    int steps = 0;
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
                                        "Sprite", "SpriteAnimation", "Parallax", "Camera",
                                        "Emitter"});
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

TEST_CASE("components are converted to JSON and back")
{
    ComponentRegistry registry{};
    registry.register_component<Enemy>();
    World world{};
    const Entity source = world.create();
    world.add<Enemy>(source, {.kind = "slime", .health = 3, .mood = Mood::Angry});
    const ComponentInfo& enemy = *registry.find("Enemy");

    const ember::Json json = enemy.to_json(world, source, nullptr);
    CHECK(json.dump(0) == R"({"kind": "slime", "health": 3, "is_boss": false, "mood": "Angry", )"
                          R"("target": {"x": 0, "y": 0}})");

    const Entity copy = world.create();
    REQUIRE(enemy.from_json(world, copy, json, nullptr).has_value());
    const Enemy& read = world.get<Enemy>(copy);
    CHECK(read.kind == "slime");
    CHECK(read.health == 3);
    CHECK(read.mood == Mood::Angry);
}

TEST_CASE("an entity without the component is converted to null")
{
    const ComponentRegistry registry{};
    World world{};
    const Entity entity = world.create();

    CHECK(registry.find("Transform")->to_json(world, entity, nullptr).is_null());
}

TEST_CASE("reading a component replaces the one the entity has")
{
    const ComponentRegistry registry{};
    World world{};
    const Entity entity = world.create();
    world.add<ember::ecs::Transform>(entity, {.position = {1.0f, 2.0f}, .rotation = 0.5f});

    const std::expected<ember::Json, ember::JsonError> json =
        ember::Json::parse(R"({"position": {"x": 5, "y": 6}})");
    REQUIRE(json.has_value());
    REQUIRE(registry.find("Transform")->from_json(world, entity, *json, nullptr).has_value());

    const auto& transform = world.get<ember::ecs::Transform>(entity);
    CHECK(transform.position == ember::Vec2{5.0f, 6.0f});
    CHECK(transform.rotation == 0.0f);
}

TEST_CASE("a component that cannot be read leaves the entity unchanged")
{
    const ComponentRegistry registry{};
    World world{};
    const Entity entity = world.create();

    const std::expected<ember::Json, ember::JsonError> json =
        ember::Json::parse(R"({"type": "Floating"})");
    REQUIRE(json.has_value());
    const std::expected<void, ember::JsonError> result =
        registry.find("RigidBody")->from_json(world, entity, *json, nullptr);

    REQUIRE_FALSE(result.has_value());
    CHECK(result.error().path == "type");
    CHECK_FALSE(world.has<ember::ecs::RigidBody>(entity));
}

TEST_CASE("every engine component is converted to JSON and back")
{
    const ComponentRegistry registry{};
    World world{};
    const Entity source = world.create();
    world.add<ember::ecs::Name>(source, {"player"});
    world.add<ember::ecs::Transform>(source, {.position = {1.5f, -2.0f}, .rotation = 0.25f});
    world.add<ember::ecs::Velocity>(source, {.value = {3.0f, 0.0f}, .angular = 1.0f});
    world.add<ember::ecs::RigidBody>(source, {.type = ember::ecs::BodyType::Kinematic});
    world.add<ember::ecs::Collider>(
        source, {.shape = ember::ecs::ColliderShape::Circle, .radius = 8.0f, .mask = 0xFFFF'FFFFu});
    world.add<ember::ecs::Sprite>(source, {.source = {{0, 0}, {16, 16}}, .layer = -2});
    world.add<ember::ecs::SpriteAnimation>(
        source, {.clips = {{.name = "run", .frames = {{.source = {{16, 0}, {16, 16}}}}}},
                 .clip = "run",
                 .speed = 2.0f});
    world.add<ember::ecs::Parallax>(source, {.depth = 0.5f, .origin = {4.0f, -8.0f}});
    world.add<ember::ecs::Camera>(source, {.zoom = 2.0f});
    world.add<ember::ecs::Emitter>(
        source, {.lifetime = std::chrono::duration<float>{0.3f}, .start_color = ember::Color::red});

    const Entity copy = world.create();
    for (const ComponentInfo& component : registry.components())
    {
        const ember::Json json = component.to_json(world, source, nullptr);
        INFO(component.name << ": " << json.dump(0));
        const std::expected<ember::Json, ember::JsonError> parsed = ember::Json::parse(json.dump());
        REQUIRE(parsed.has_value());
        REQUIRE(component.from_json(world, copy, *parsed, nullptr).has_value());
        CHECK(component.to_json(world, copy, nullptr) == json);
    }
    CHECK(world.get<ember::ecs::Collider>(copy) == world.get<ember::ecs::Collider>(source));
    CHECK(world.get<ember::ecs::Emitter>(copy).lifetime ==
          world.get<ember::ecs::Emitter>(source).lifetime);
    CHECK(world.get<ember::ecs::SpriteAnimation>(copy).clips[0].frames ==
          world.get<ember::ecs::SpriteAnimation>(source).clips[0].frames);
}

TEST_CASE("lists in fields are written element by element")
{
    const ComponentRegistry registry{};
    World world{};
    const Entity entity = world.create();
    world.add<ember::ecs::SpriteAnimation>(
        entity,
        {.clips = {{.name = "blink",
                    .frames = {{.source = {{0, 0}, {8, 8}}}, {.source = {{8, 0}, {8, 8}}}}}},
         .clip = "blink"});

    const std::vector<ComponentField> fields =
        registry.find("SpriteAnimation")->fields(world, entity);

    REQUIRE_FALSE(fields.empty());
    CHECK(fields[0].name == "clips");
    CHECK(fields[0].value ==
          "[{name: blink, frames: [{source: {position: {x: 0, y: 0}, size: {x: 8, y: 8}}, "
          "duration: 0.1s}, {source: {position: {x: 8, y: 0}, size: {x: 8, y: 8}}, "
          "duration: 0.1s}], is_looping: true}]");
}

TEST_CASE("fields give their numbers, units and parts")
{
    ComponentRegistry registry{};
    registry.register_component<Walker>();
    World world{};
    const Entity entity = world.create();
    world.add<Walker>(entity, {.speed = 2.5f,
                               .rest = std::chrono::duration<float>{0.5f},
                               .steps = 3,
                               .target = {1.5f, -2.0f}});

    const std::vector<ComponentField> fields = registry.find("Walker")->fields(world, entity);

    REQUIRE(fields.size() == 4);
    CHECK(fields[0].number == 2.5);
    CHECK(fields[0].unit.empty());
    CHECK(fields[1].number == 0.5);
    CHECK(fields[1].unit == "s");
    CHECK_FALSE(fields[2].number.has_value());
    CHECK_FALSE(fields[3].number.has_value());
    REQUIRE(fields[3].parts.size() == 2);
    CHECK(fields[3].parts[0].name == "x");
    CHECK(fields[3].parts[0].number == 1.5);
    CHECK(fields[3].parts[1].name == "y");
    CHECK(fields[3].parts[1].number == -2.0);
}

TEST_CASE("fields tell how they can be edited")
{
    ComponentRegistry registry{};
    registry.register_component<Enemy>();
    World world{};
    const Entity entity = world.create();
    world.add<Enemy>(entity);
    world.add<ember::ecs::Sprite>(entity);

    const std::vector<ComponentField> enemy = registry.find("Enemy")->fields(world, entity);
    REQUIRE(enemy.size() == 5);
    CHECK(enemy[0].kind == FieldKind::Text);
    CHECK(enemy[1].kind == FieldKind::Integer);
    CHECK(enemy[1].minimum == std::numeric_limits<int>::min());
    CHECK(enemy[1].maximum == std::numeric_limits<int>::max());
    CHECK(enemy[2].kind == FieldKind::Boolean);
    CHECK(enemy[3].kind == FieldKind::Choice);
    CHECK(std::ranges::equal(enemy[3].choices, std::array{"Calm", "Angry"}));
    CHECK(enemy[4].kind == FieldKind::ReadOnly);
    CHECK(enemy[4].parts[0].kind == FieldKind::Number);

    const std::vector<ComponentField> sprite = registry.find("Sprite")->fields(world, entity);
    CHECK(sprite[0].name == "texture");
    CHECK(sprite[0].kind == FieldKind::ReadOnly);
    CHECK(sprite[0].parts[0].kind == FieldKind::ReadOnly);
    CHECK(sprite[2].name == "tint");
    CHECK(sprite[2].kind == FieldKind::Color);
    CHECK(sprite[2].parts[0].maximum == 255);
}

TEST_CASE("setting a field leaves the other fields as they are")
{
    ComponentRegistry registry{};
    registry.register_component<Enemy>();
    World world{};
    const Entity entity = world.create();
    world.add<Enemy>(entity, {.kind = "slime", .health = 3, .target = {1.0f, 2.0f}});
    const ComponentInfo& info = *registry.find("Enemy");

    CHECK(info.set_field(world, entity, "health", ember::Json{8.0}).has_value());
    CHECK(info.set_field(world, entity, "mood", ember::Json{"Angry"}).has_value());
    CHECK(info.set_field(world, entity, "target.y", ember::Json{-4.5}).has_value());

    const Enemy& enemy = world.get<Enemy>(entity);
    CHECK(enemy.kind == "slime");
    CHECK(enemy.health == 8);
    CHECK(enemy.mood == Mood::Angry);
    CHECK(enemy.target == ember::Vec2{1.0f, -4.5f});
}

TEST_CASE("a field that cannot be set leaves the component unchanged")
{
    ComponentRegistry registry{};
    registry.register_component<Enemy>();
    World world{};
    const Entity entity = world.create();
    world.add<Enemy>(entity, {.health = 3});
    world.add<ember::ecs::Sprite>(entity, {.texture = {.index = 5, .generation = 1}});
    const ComponentInfo& enemy = *registry.find("Enemy");
    const ComponentInfo& sprite = *registry.find("Sprite");

    const auto wrong_type = enemy.set_field(world, entity, "health", ember::Json{"many"});
    REQUIRE_FALSE(wrong_type.has_value());
    CHECK(wrong_type.error().path == "health");
    CHECK_FALSE(enemy.set_field(world, entity, "armor", ember::Json{1.0}).has_value());
    CHECK_FALSE(enemy.set_field(world, entity, "health.x", ember::Json{1.0}).has_value());
    CHECK_FALSE(sprite.set_field(world, entity, "texture", ember::Json{}).has_value());
    CHECK_FALSE(sprite.set_field(world, entity, "texture.index", ember::Json{1.0}).has_value());
    CHECK_FALSE(sprite.set_field(world, entity, "tint.r", ember::Json{300.0}).has_value());

    CHECK(world.get<Enemy>(entity).health == 3);
    CHECK(world.get<ember::ecs::Sprite>(entity).texture.index == 5);
}

TEST_CASE("a field of a component the entity does not have cannot be set")
{
    const ComponentRegistry registry{};
    World world{};
    const Entity entity = world.create();

    CHECK_FALSE(registry.find("Transform")
                    ->set_field(world, entity, "rotation", ember::Json{1.0})
                    .has_value());
}
