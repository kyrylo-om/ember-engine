#include <catch_amalgamated.hpp>

import ember.assets;
import ember.common;
import ember.core;
import ember.ecs;
import ember.platform;
import std;

using ember::JsonError;
using ember::Vec2;
using ember::assets::AssetCatalog;
using ember::assets::AssetManager;
using ember::assets::AssetsPlugin;
using ember::assets::load_scene;
using ember::assets::save_scene;
using ember::core::Application;
using ember::ecs::ComponentRegistry;
using ember::ecs::Entity;
using ember::ecs::Name;
using ember::ecs::Sprite;
using ember::ecs::Transform;
using ember::ecs::World;

namespace
{

constexpr unsigned char pixel_bmp[] = {
#embed "data/pixel.bmp"
};

// A component defined by a game, as opposed to the engine components.
struct Coin
{
    int value = 1;
    bool is_collected = false;
};

std::vector<Entity> load(World& world, std::string_view text)
{
    std::expected<std::vector<Entity>, JsonError> entities = load_scene(world, text);
    if (!entities)
    {
        FAIL(entities.error().path << ": " << entities.error().message);
    }
    return *std::move(entities);
}

std::string error_of(World& world, std::string_view text)
{
    const std::expected<std::vector<Entity>, JsonError> entities = load_scene(world, text);
    REQUIRE_FALSE(entities.has_value());
    return std::format("{}: {}", entities.error().path, entities.error().message);
}

} // namespace

TEST_CASE("a scene lists the entities with their registered components")
{
    World world{};
    world.insert_resource(ComponentRegistry{});
    const Entity player = world.create();
    world.add<Name>(player, {"player"});
    world.add<Transform>(player, {.position = {64.0f, 32.0f}});
    world.create();

    CHECK(save_scene(world) == R"({
    "entities": [
        {
            "Name": {"value": "player"},
            "Transform": {
                "position": {"x": 64, "y": 32},
                "rotation": 0,
                "scale": {"x": 1, "y": 1}
            }
        }
    ]
}
)");
}

TEST_CASE("a saved scene loads as the same entities")
{
    World source{};
    source.insert_resource(ComponentRegistry{}).register_component<Coin>();
    for (int value = 1; value <= 3; ++value)
    {
        const Entity coin = source.create();
        source.add<Name>(coin, {std::format("coin {}", value)});
        source.add<Transform>(coin, {.position = {static_cast<float>(value) * 10.0f, 0.5f}});
        source.add<Coin>(coin, {.value = value, .is_collected = value == 2});
    }
    const std::string scene = save_scene(source);

    World target{};
    target.insert_resource(ComponentRegistry{}).register_component<Coin>();
    const std::vector<Entity> entities = load(target, scene);

    REQUIRE(entities.size() == 3);
    CHECK(target.get<Name>(entities[1]).value == "coin 2");
    CHECK(target.get<Transform>(entities[2]).position == Vec2{30.0f, 0.5f});
    CHECK(target.get<Coin>(entities[1]).is_collected);
    CHECK(target.get<Coin>(entities[2]).value == 3);
    CHECK(save_scene(target) == scene);
}

TEST_CASE("a scene can be saved with only some of the entities")
{
    World world{};
    std::vector<Entity> entities{};
    for (const std::string_view name : {"a", "b", "c"})
    {
        entities.push_back(world.create());
        world.add<Name>(entities.back(), {std::string{name}});
    }
    const Entity destroyed = world.create();
    world.add<Name>(destroyed, {"gone"});
    world.destroy(destroyed);

    const std::string scene = save_scene(world, std::vector{entities[2], entities[0], destroyed});

    World target{};
    const std::vector<Entity> loaded = load(target, scene);
    REQUIRE(loaded.size() == 2);
    CHECK(target.get<Name>(loaded[0]).value == "c");
    CHECK(target.get<Name>(loaded[1]).value == "a");
}

TEST_CASE("a scene written by hand only needs the values that differ")
{
    World world{};
    const std::vector<Entity> entities = load(world, R"({"entities": [
        {"Transform": {"position": {"x": 5}}, "RigidBody": {"type": "Static"}},
        {}
    ]})");

    REQUIRE(entities.size() == 2);
    const Transform& transform = world.get<Transform>(entities[0]);
    CHECK(transform.position == Vec2{5.0f, 0.0f});
    CHECK(transform.scale == Vec2{1.0f, 1.0f});
    CHECK(world.get<ember::ecs::RigidBody>(entities[0]).type == ember::ecs::BodyType::Static);
    CHECK(world.is_alive(entities[1]));
}

TEST_CASE("a world without a registry saves and loads the engine components")
{
    World world{};
    const Entity entity = world.create();
    world.add<Name>(entity, {"lamp"});
    world.add<Coin>(entity);

    const std::string scene = save_scene(world);
    CHECK(scene.find("Coin") == std::string::npos);

    World target{};
    const std::vector<Entity> entities = load(target, scene);
    REQUIRE(entities.size() == 1);
    CHECK(target.get<Name>(entities[0]).value == "lamp");
}

TEST_CASE("errors in a scene are reported with their path")
{
    World world{};
    CHECK(error_of(world, "{").starts_with(": line 1, column 2"));
    CHECK(error_of(world, "[]") == ": expected an object with an array \"entities\"");
    CHECK(error_of(world, R"({"entities": [{}, 3]})") == "entities.1: expected an object");
    CHECK(error_of(world, R"({"entities": [{"Coin": {}}]})") ==
          "entities.0: no component \"Coin\" is registered");
    CHECK(error_of(world, R"({"entities": [{"Transform": {"position": []}}]})") ==
          "entities.0.Transform.position: expected an object");
    CHECK(error_of(world, R"({"entities": [{"Name": 1}]})") ==
          "entities.0.Name: expected an object");
}

TEST_CASE("a scene that cannot be loaded creates no entities")
{
    World world{};
    const Entity existing = world.create();

    error_of(world, R"({"entities": [{"Name": {"value": "a"}}, {"Name": {"value": 2}}]})");

    CHECK(world.entities() == std::vector<Entity>{existing});
}

TEST_CASE("handles are saved as null and cannot be loaded without assets")
{
    World world{};
    const Entity entity = world.create();
    world.add<Sprite>(entity, {.texture = {.index = 1, .generation = 1}});

    CHECK(save_scene(world).find(R"("texture": null)") != std::string::npos);
    CHECK(error_of(world, R"({"entities": [{"Sprite": {"texture": "pixel.bmp"}}]})") ==
          "entities.0.Sprite.texture: cannot load \"pixel.bmp\" without assets");
}

TEST_CASE("a scene embedded in the catalog is read as text")
{
    constexpr std::string_view scene = R"({"entities": [{"Name": {"value": "embedded"}}]})";
    AssetCatalog catalog{};
    catalog.add("level.json", std::as_bytes(std::span{scene}));
    World world{};

    REQUIRE(catalog.find_text("level.json") == scene);
    CHECK_FALSE(catalog.find_text("missing.json").has_value());
    const std::vector<Entity> entities = load(world, *catalog.find_text("level.json"));
    REQUIRE(entities.size() == 1);
    CHECK(world.get<Name>(entities[0]).value == "embedded");
}

// Needs a display; skipped on a machine without one.
TEST_CASE("textures are saved by the name they were loaded from")
{
    Application app;
    app.add_plugin(ember::platform::PlatformPlugin{
        .settings = {.window = {.title = "Ember scene test", .width = 320, .height = 240},
                     .is_audio_enabled = false}});
    if (app.world().try_resource<ember::platform::Window>() == nullptr)
    {
        SKIP("no window can be opened on this machine");
    }
    app.add_plugin(AssetsPlugin{});
    app.world().resource<AssetCatalog>().add("pixel.bmp", std::as_bytes(std::span{pixel_bmp}));
    World& world = app.world();
    AssetManager& manager = world.resource<AssetManager>();
    const auto texture = manager.load_texture("pixel.bmp");
    REQUIRE(texture.has_value());
    CHECK(manager.name_of(*texture) == "pixel.bmp");
    const Entity entity = world.create();
    world.add<Sprite>(entity, {.texture = *texture});

    const std::string scene = save_scene(world);
    CHECK(scene.find(R"("texture": "pixel.bmp")") != std::string::npos);

    manager.unload("pixel.bmp");
    CHECK_FALSE(manager.name_of(*texture).has_value());
    const std::vector<Entity> entities = load(world, scene);
    REQUIRE(entities.size() == 1);
    const ember::Handle<ember::Texture> reloaded = world.get<Sprite>(entities[0]).texture;
    CHECK(manager.name_of(reloaded) == "pixel.bmp");
    CHECK(world.resource<ember::platform::Graphics>().texture_size(reloaded) == Vec2{2.0f, 1.0f});
}
