#include <catch_amalgamated.hpp>

import ember.common;
import std;

namespace
{

enum class Kind
{
    Ground,
    Water,
    Lava = 9
};

struct Tile
{
    ember::Vec2 position{};
    Kind kind = Kind::Ground;
    std::uint8_t height = 0;
    bool is_solid = true;
};

struct Level
{
    std::string name{};
    std::vector<Tile> tiles{};
    std::chrono::duration<float> time_limit{60.0f};
    float gravity = 9.8f;
};

struct Decal
{
    ember::Handle<ember::Texture> texture{};
    ember::Color tint{};
};

// Pretends to be an asset manager with one texture, "moss.png", in slot 4.
class FakeAssets : public ember::AssetNames
{
public:
    static constexpr ember::Handle<ember::Texture> moss{.index = 4, .generation = 1};

    std::optional<std::string> name_of(ember::Handle<ember::Texture> texture) const override
    {
        return texture == moss ? std::optional<std::string>{"moss.png"} : std::nullopt;
    }
    std::optional<std::string> name_of(ember::Handle<ember::Sound>) const override
    {
        return std::nullopt;
    }
    std::optional<std::string> name_of(ember::Handle<ember::Music>) const override
    {
        return std::nullopt;
    }
    std::optional<ember::Handle<ember::Texture>> load(std::string_view name,
                                                      ember::Texture) override
    {
        return name == "moss.png" ? std::optional{moss} : std::nullopt;
    }
    std::optional<ember::Handle<ember::Sound>> load(std::string_view, ember::Sound) override
    {
        return std::nullopt;
    }
    std::optional<ember::Handle<ember::Music>> load(std::string_view, ember::Music) override
    {
        return std::nullopt;
    }
};

ember::Json parse(std::string_view text)
{
    std::expected<ember::Json, ember::JsonError> json = ember::Json::parse(text);
    REQUIRE(json.has_value());
    return *std::move(json);
}

} // namespace

TEST_CASE("JSON scalars are parsed")
{
    CHECK(parse("null").is_null());
    CHECK(parse("true").as_bool() == true);
    CHECK(parse(" false ").as_bool() == false);
    CHECK(parse("-12.5e1").as_number() == -125.0);
    CHECK(parse("0").as_number() == 0.0);
    CHECK(*parse(R"("a\"b\\c\n")").as_string() == "a\"b\\c\n");
}

TEST_CASE("JSON strings decode unicode escapes into UTF-8")
{
    CHECK(*parse(R"("\u00e9")").as_string() == "\xC3\xA9");
    CHECK(*parse(R"("\u2603")").as_string() == "\xE2\x98\x83");
    // U+1F600 is written as a surrogate pair
    CHECK(*parse(R"("\ud83d\ude00")").as_string() == "\xF0\x9F\x98\x80");
}

TEST_CASE("JSON arrays and objects are parsed in order")
{
    const ember::Json json = parse(R"({"b": [1, 2, {"c": null}], "a": {}})");
    const ember::Json::Object* members = json.as_object();
    REQUIRE(members != nullptr);
    REQUIRE(members->size() == 2);
    CHECK((*members)[0].first == "b");
    CHECK((*members)[1].first == "a");
    const ember::Json::Array* elements = json.find("b")->as_array();
    REQUIRE(elements != nullptr);
    CHECK(elements->size() == 3);
    CHECK((*elements)[2].find("c")->is_null());
    CHECK(json.find("missing") == nullptr);
}

TEST_CASE("invalid JSON reports the line and column of the error")
{
    const auto error_of = [](std::string_view text)
    {
        std::expected<ember::Json, ember::JsonError> json = ember::Json::parse(text);
        REQUIRE_FALSE(json.has_value());
        return json.error().message;
    };

    CHECK(error_of("{\n  \"a\" 1\n}") == "line 2, column 7: expected ':'");
    CHECK(error_of("[1, 2") == "line 1, column 6: expected ',' or ']'");
    CHECK(error_of("\"open").starts_with("line 1, column 6"));
    CHECK(error_of("tru").ends_with("expected a value"));
    CHECK(error_of("1 2").ends_with("unexpected text after the value"));
    CHECK(error_of("01").ends_with("unexpected text after the value"));
    CHECK(error_of(R"("\x")").ends_with("unknown escape sequence"));
    CHECK(error_of(std::string(1000, '[')).ends_with("nested too deeply"));
}

TEST_CASE("JSON is written with small containers on one line")
{
    const ember::Json json =
        parse(R"({"name": "a\tb", "position": {"x": 1, "y": -2.5}, "tags": [], "on": true})");
    CHECK(json.dump() == R"({
    "name": "a\tb",
    "position": {"x": 1, "y": -2.5},
    "tags": [],
    "on": true
})");
    CHECK(json.dump(0) ==
          R"({"name": "a\tb", "position": {"x": 1, "y": -2.5}, "tags": [], "on": true})");
}

TEST_CASE("written JSON reads back as the same value")
{
    const ember::Json json = parse(R"([0.1, 1e300, -0, "\u0001 \u00e9", {"a": [[]]}])");
    CHECK(parse(json.dump()) == json);
    CHECK(parse(json.dump(0)) == json);
}

TEST_CASE("aggregates are converted to JSON field by field")
{
    const Level level{
        .name = "cave",
        .tiles = {{.position = {1.0f, 2.0f}, .kind = Kind::Water, .height = 3}},
        .time_limit = std::chrono::duration<float>{30.0f},
        .gravity = 0.6f,
    };

    CHECK(ember::to_json(level).dump() == R"({
    "name": "cave",
    "tiles": [
        {
            "position": {"x": 1, "y": 2},
            "kind": "Water",
            "height": 3,
            "is_solid": true
        }
    ],
    "time_limit": 30,
    "gravity": 0.6
})");
}

TEST_CASE("aggregates read back from JSON are equal to the original")
{
    const Level level{
        .name = "cave",
        .tiles = {{.position = {1.5f, -2.0f}, .kind = Kind::Lava, .height = 255},
                  {.is_solid = false}},
        .time_limit = std::chrono::duration<float>{0.1f},
        .gravity = 0.6f,
    };

    const std::expected<Level, ember::JsonError> read =
        ember::from_json<Level>(parse(ember::to_json(level).dump()));
    REQUIRE(read.has_value());
    CHECK(read->name == level.name);
    REQUIRE(read->tiles.size() == 2);
    CHECK(read->tiles[0].position == level.tiles[0].position);
    CHECK(read->tiles[0].kind == Kind::Lava);
    CHECK(read->tiles[0].height == 255);
    CHECK_FALSE(read->tiles[1].is_solid);
    CHECK(read->time_limit == level.time_limit);
    CHECK(read->gravity == level.gravity);
}

TEST_CASE("members missing in JSON keep their default values")
{
    const std::expected<Tile, ember::JsonError> tile =
        ember::from_json<Tile>(parse(R"({"kind": 9})"));
    REQUIRE(tile.has_value());
    CHECK(tile->kind == Kind::Lava);
    CHECK(tile->position == ember::Vec2{});
    CHECK(tile->is_solid);
}

TEST_CASE("reading JSON of the wrong shape reports the path of the value")
{
    const auto error_of = [](std::string_view text)
    {
        const std::expected<Level, ember::JsonError> level = ember::from_json<Level>(parse(text));
        REQUIRE_FALSE(level.has_value());
        return std::format("{}: {}", level.error().path, level.error().message);
    };

    CHECK(error_of(R"([])") == ": expected an object");
    CHECK(error_of(R"({"name": 3})") == "name: expected a string");
    CHECK(error_of(R"({"tiles": [{}, {"position": {"x": "1"}}]})") ==
          "tiles.1.position.x: expected a number");
    CHECK(error_of(R"({"tiles": [{"height": 256}]})") ==
          "tiles.0.height: 256 does not fit into the type of the value");
    CHECK(error_of(R"({"tiles": [{"height": 1.5}]})") == "tiles.0.height: expected an integer");
    CHECK(error_of(R"({"tiles": [{"kind": "Sand"}]})") ==
          "tiles.0.kind: Kind has no enumerator \"Sand\"");
    CHECK(error_of(R"({"gravty": 1})") == ": Level has no member \"gravty\"");
}

TEST_CASE("asset handles are stored by the name of the asset")
{
    FakeAssets assets{};
    const Decal decal{.texture = FakeAssets::moss, .tint = ember::Color::red};

    const ember::Json json = ember::to_json(decal, &assets);
    CHECK(*json.find("texture")->as_string() == "moss.png");

    const std::expected<Decal, ember::JsonError> read = ember::from_json<Decal>(json, &assets);
    REQUIRE(read.has_value());
    CHECK(read->texture == FakeAssets::moss);
    CHECK(read->tint == ember::Color::red);
}

TEST_CASE("asset handles without names are null")
{
    FakeAssets assets{};
    CHECK(ember::to_json(Decal{.texture = FakeAssets::moss}).find("texture")->is_null());
    CHECK(ember::to_json(Decal{.texture = {.index = 9, .generation = 1}}, &assets)
              .find("texture")
              ->is_null());

    const std::expected<Decal, ember::JsonError> empty =
        ember::from_json<Decal>(parse(R"({"texture": null})"));
    REQUIRE(empty.has_value());
    CHECK(empty->texture == ember::Handle<ember::Texture>{});

    const auto error_of = [&](std::string_view text, ember::AssetNames* names)
    {
        const std::expected<Decal, ember::JsonError> read =
            ember::from_json<Decal>(parse(text), names);
        REQUIRE_FALSE(read.has_value());
        return read.error().message;
    };
    CHECK(error_of(R"({"texture": "moss.png"})", nullptr) ==
          "cannot load \"moss.png\" without assets");
    CHECK(error_of(R"({"texture": "rock.png"})", &assets) == "cannot load \"rock.png\"");
}
