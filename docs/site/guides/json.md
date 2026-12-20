# JSON and settings

`ember::Json` reads and writes JSON documents, and `ember::to_json` and `ember::from_json`
convert any struct to and from JSON. Scenes are built on them; games use them directly for
settings, save files and other data.

## Reading a struct

```cpp
struct Settings
{
    float volume = 0.8f;
    bool is_fullscreen = false;
    std::string player_name = "Ember";
    std::vector<int> high_scores;
};

std::expected<Settings, ember::JsonError> settings =
    ember::Json::parse(*catalog.find_text("settings.json"))
        .and_then([](const ember::Json& json) { return ember::from_json<Settings>(json); });
if (!settings)
{
    ember::core::log_warning("settings.json: {}: {}", settings.error().path,
                             settings.error().message);
}
```

```json
{"volume": 0.5, "high_scores": [1200, 950]}
```

- Members missing in the JSON keep their default values, so old files keep working when a new
  setting is added.
- Members of the JSON that the struct does not have are errors, so typos are found.
- `JsonError::path` names the wrong value, such as `high_scores.1`, and
  `JsonError::message` says what is wrong.

## Writing a struct

```cpp
const ember::Json json = ember::to_json(settings);
std::ofstream{"settings.json"} << json.dump();   // indented by 4 spaces
```

Arrays and objects that contain only numbers, strings and other single values are written on
one line, so files stay short and readable.

## Supported types

Numbers, `bool`, `std::string`, enums (by the names of their enumerators),
`std::chrono::duration` (as its count, so seconds for `std::chrono::duration<float>`),
`std::vector`, structs of these, and texture, sound and music handles. Handles need an
`ember::AssetNames` object that turns them into names and back; scenes pass the asset manager
for that.

## The JSON value

`ember::Json` holds null, a boolean, a number, a string, an array or an object, and can be
read without converting to a struct:

```cpp
const auto json = ember::Json::parse(R"({"level": 3, "name": "caves"})");
if (json)
{
    if (const ember::Json* level = json->find("level"))
    {
        const std::optional<double> number = level->as_number();
    }
}
```

Objects keep the order of their members. Numbers are stored as `double`, so whole numbers are
exact up to 2⁵³. Parse errors name the line and column.

## How the conversion works

`to_json` and `from_json` use C++26 static reflection: at compile time they go over the members
of the struct with `template for` and get their names with `std::meta::identifier_of`. The
compiler generates the conversion for each type, so there is no per-type code to write or to
keep in sync when a field is added. See [C++26 in Ember](../concepts/modern-cpp.md).

:::{seealso}
Every type and function used here is described on the API page {doc}`ember.common </api/common>`.
:::
