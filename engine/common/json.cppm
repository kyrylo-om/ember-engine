// A JSON value with a parser and a writer, and conversion of any aggregate to and from JSON
// with C++26 reflection. Saving a type needs no code for that type: its members are visited at
// compile time, the same way as in for_each_field.
export module ember.common:json;

import :handle;
import :reflect;
import std;

export namespace ember
{

/// Where and why reading JSON failed.
struct JsonError
{
    /// Path of the value that could not be read, with names of members and indices of array
    /// elements separated by dots, for example "position.x" or "entities.3.Transform". Empty
    /// for the whole document.
    std::string path{};
    /// What is wrong, for example "expected a number".
    std::string message{};
};

/// A JSON value: null, a boolean, a number, a string, an array or an object.
///
/// Numbers are stored as double, so integers are exact up to 2^53. Objects keep their members
/// in the order they were added or read, which keeps written files in a stable order.
class Json
{
public:
    /// Elements of an array.
    using Array = std::vector<Json>;
    /// Members of an object as name and value pairs, in order.
    using Object = std::vector<std::pair<std::string, Json>>;

    /// Creates null.
    Json() = default;
    /// Creates null.
    explicit Json(std::nullptr_t);
    /// Creates a boolean.
    explicit Json(bool value);
    /// Creates a number.
    explicit Json(double value);
    /// Creates a string.
    explicit Json(std::string value);
    /// Creates a string.
    explicit Json(std::string_view value);
    /// Creates a string.
    explicit Json(const char* value);
    /// Creates an array.
    explicit Json(Array value);
    /// Creates an object.
    explicit Json(Object value);

    /// Reads a JSON document.
    /// @param text The document, in UTF-8.
    /// @return The value, or the position and reason of the first error. The path of the
    /// error is empty and its message starts with the line and column, for example
    /// "line 3, column 7: expected ':'".
    [[nodiscard]] static std::expected<Json, JsonError> parse(std::string_view text);

    /// Writes the value as a JSON document.
    /// @param indent Number of spaces per level. Arrays and objects that contain no arrays or
    /// objects are written on one line, the others with one element per line. With 0 the
    /// whole document is written on one line.
    /// @return The document. Numbers that are not finite are written as null, as JSON has no
    /// representation for them.
    [[nodiscard]] std::string dump(int indent = 4) const;

    /// Returns true if the value is null.
    bool is_null() const;
    /// Returns the boolean, or nothing if the value is not a boolean.
    std::optional<bool> as_bool() const;
    /// Returns the number, or nothing if the value is not a number.
    std::optional<double> as_number() const;
    /// Returns the string, or nullptr if the value is not a string.
    const std::string* as_string() const;
    /// Returns the elements, or nullptr if the value is not an array.
    const Array* as_array() const;
    /// Returns the members, or nullptr if the value is not an object.
    const Object* as_object() const;

    /// Returns the member with the given name.
    /// @param name Name of the member.
    /// @return The first member with this name, or nullptr if the value is not an object or
    /// has no such member.
    const Json* find(std::string_view name) const;

    /// Compares two values. Objects are equal only if their members are in the same order.
    bool operator==(const Json&) const = default;

private:
    std::variant<std::nullptr_t, bool, double, std::string, Array, Object> m_value{};
};

/// Converts asset handles to the names they were loaded from and back, while values are
/// converted to and from JSON. A handle is only valid while the program runs, so files store
/// the name of the asset instead.
class AssetNames
{
public:
    virtual ~AssetNames() = default;

    /// Returns the name a texture was loaded from, or nothing if it is unknown.
    [[nodiscard]] virtual std::optional<std::string> name_of(Handle<Texture> texture) const = 0;
    /// Returns the name a sound was loaded from, or nothing if it is unknown.
    [[nodiscard]] virtual std::optional<std::string> name_of(Handle<Sound> sound) const = 0;
    /// Returns the name music was loaded from, or nothing if it is unknown.
    [[nodiscard]] virtual std::optional<std::string> name_of(Handle<Music> music) const = 0;

    /// Loads a texture by name, or nothing if it cannot be loaded.
    [[nodiscard]] virtual std::optional<Handle<Texture>> load(std::string_view name, Texture) = 0;
    /// Loads a sound by name, or nothing if it cannot be loaded.
    [[nodiscard]] virtual std::optional<Handle<Sound>> load(std::string_view name, Sound) = 0;
    /// Loads music by name, or nothing if it cannot be loaded.
    [[nodiscard]] virtual std::optional<Handle<Music>> load(std::string_view name, Music) = 0;
};

} // namespace ember

namespace ember
{

// Integers are exact in a double only up to 2^53, so larger ones are not read.
constexpr double max_exact_integer = 9007199254740992.0;

// Reads one value of type T. Defined after the specializations it uses, below.
template <typename T>
std::expected<void, JsonError> read_json(const Json& json, T& value, AssetNames* names);

// Puts a name in front of the path of an error from a member or an element.
inline JsonError prefix_path(JsonError error, std::string_view name)
{
    error.path = error.path.empty() ? std::string{name} : std::format("{}.{}", name, error.path);
    return error;
}

inline std::unexpected<JsonError> type_error(std::string_view expected)
{
    return std::unexpected{JsonError{.message = std::format("expected {}", expected)}};
}

template <typename T>
struct IsHandle : std::false_type
{
};

template <typename T>
struct IsHandle<Handle<T>> : std::true_type
{
    using Tag = T;
};

template <typename T>
struct IsDuration : std::false_type
{
};

template <typename Rep, typename Period>
struct IsDuration<std::chrono::duration<Rep, Period>> : std::true_type
{
};

template <typename T>
struct IsVector : std::false_type
{
};

template <typename T>
struct IsVector<std::vector<T>> : std::true_type
{
};

// A float is widened to the double with the shortest decimal text that reads back as the same
// float, so 0.6f is written as 0.6 and not as 0.6000000238418579.
inline double widen_float(float value)
{
    constexpr std::size_t max_float_text = 32;
    std::array<char, max_float_text> text{};
    const std::to_chars_result written =
        std::to_chars(text.data(), text.data() + text.size(), value);
    double result = 0.0;
    std::from_chars(text.data(), written.ptr, result);
    return result;
}

} // namespace ember

export namespace ember
{

/// Converts a value to JSON.
///
/// Supported types: bool, integers and floating-point numbers, std::string, enums (written as
/// the name of their enumerator), std::chrono::duration (written as its count), std::vector of
/// a supported type, `Handle<Texture>`, `Handle<Sound>` and `Handle<Music>` (written as the
/// name of the asset), and aggregates of supported types (written as objects with a member for
/// each data member).
/// @tparam T Type of the value. Other types do not compile.
/// @param value Value to convert.
/// @param names Gives the names of asset handles. Without it, or for a handle whose name it
/// does not know, the handle is written as null.
/// @return The JSON value.
template <typename T>
[[nodiscard]] Json to_json(const T& value, const AssetNames* names = nullptr)
{
    if constexpr (std::is_same_v<T, bool>)
    {
        return Json{value};
    }
    else if constexpr (std::is_same_v<T, float>)
    {
        return Json{widen_float(value)};
    }
    else if constexpr (std::is_arithmetic_v<T>)
    {
        return Json{static_cast<double>(value)};
    }
    else if constexpr (std::is_same_v<T, std::string>)
    {
        return Json{value};
    }
    else if constexpr (std::is_enum_v<T>)
    {
        if (const std::optional<std::string_view> name = enum_to_string(value))
        {
            return Json{*name};
        }
        return Json{static_cast<double>(std::to_underlying(value))};
    }
    else if constexpr (IsDuration<T>::value)
    {
        return to_json(value.count(), names);
    }
    else if constexpr (IsHandle<T>::value)
    {
        static_assert(!std::is_same_v<typename IsHandle<T>::Tag, Font>,
                      "a font handle has no single name, as fonts are loaded in a size");
        if (names != nullptr)
        {
            if (std::optional<std::string> name = names->name_of(value))
            {
                return Json{std::move(*name)};
            }
        }
        return Json{};
    }
    else if constexpr (IsVector<T>::value)
    {
        Json::Array elements{};
        elements.reserve(value.size());
        for (const auto& element : value)
        {
            elements.push_back(to_json(element, names));
        }
        return Json{std::move(elements)};
    }
    else if constexpr (std::is_aggregate_v<T>)
    {
        Json::Object members{};
        for_each_field(value, [&](std::string_view name, const auto& field)
                       { members.emplace_back(std::string{name}, to_json(field, names)); });
        return Json{std::move(members)};
    }
    else
    {
        static_assert(false, "this type cannot be converted to JSON");
    }
}

/// Reads a value from JSON.
///
/// Supports the same types as `to_json`. An aggregate starts from its default value, so members
/// missing in the JSON keep their default values. An enum is read from the name of an
/// enumerator or from its number. A null handle is read as an empty handle.
/// @tparam T Type of the value. Other types do not compile.
/// @param json JSON value to read.
/// @param names Loads assets for handles by name. Without it, a handle given by name is an
/// error.
/// @return The value, or the path and reason of the first error. Unknown members of an object
/// are errors too, so a misspelled name is not ignored.
template <typename T>
[[nodiscard]] std::expected<T, JsonError> from_json(const Json& json, AssetNames* names = nullptr)
{
    static_assert(std::is_default_constructible_v<T>, "values are read into a default value");
    T value{};
    if (std::expected<void, JsonError> result = read_json(json, value, names); !result)
    {
        return std::unexpected{std::move(result.error())};
    }
    return value;
}

} // namespace ember

namespace ember
{

template <typename T>
std::expected<void, JsonError> read_json(const Json& json, T& value, AssetNames* names)
{
    if constexpr (std::is_same_v<T, bool>)
    {
        const std::optional<bool> boolean = json.as_bool();
        if (!boolean)
        {
            return type_error("a boolean");
        }
        value = *boolean;
    }
    else if constexpr (std::is_integral_v<T>)
    {
        const std::optional<double> number = json.as_number();
        if (!number || std::trunc(*number) != *number)
        {
            return type_error("an integer");
        }
        if (std::abs(*number) > max_exact_integer ||
            *number < static_cast<double>(std::numeric_limits<T>::lowest()) ||
            *number > static_cast<double>(std::numeric_limits<T>::max()))
        {
            return std::unexpected{JsonError{
                .message = std::format("{} does not fit into the type of the value", *number)}};
        }
        value = static_cast<T>(*number);
    }
    else if constexpr (std::is_floating_point_v<T>)
    {
        const std::optional<double> number = json.as_number();
        if (!number)
        {
            return type_error("a number");
        }
        value = static_cast<T>(*number);
    }
    else if constexpr (std::is_same_v<T, std::string>)
    {
        const std::string* text = json.as_string();
        if (text == nullptr)
        {
            return type_error("a string");
        }
        value = *text;
    }
    else if constexpr (std::is_enum_v<T>)
    {
        if (const std::string* name = json.as_string())
        {
            const std::optional<T> enumerator = enum_from_string<T>(*name);
            if (!enumerator)
            {
                return std::unexpected{JsonError{
                    .message = std::format("{} has no enumerator \"{}\"", type_name<T>(), *name)}};
            }
            value = *enumerator;
            return {};
        }
        std::underlying_type_t<T> number{};
        if (std::expected<void, JsonError> result = read_json(json, number, names); !result)
        {
            return type_error("the name of an enumerator");
        }
        value = static_cast<T>(number);
    }
    else if constexpr (IsDuration<T>::value)
    {
        typename T::rep count{};
        if (std::expected<void, JsonError> result = read_json(json, count, names); !result)
        {
            return result;
        }
        value = T{count};
    }
    else if constexpr (IsHandle<T>::value)
    {
        using Tag = typename IsHandle<T>::Tag;
        static_assert(!std::is_same_v<Tag, Font>,
                      "a font handle has no single name, as fonts are loaded in a size");
        if (json.is_null())
        {
            value = T{};
            return {};
        }
        const std::string* name = json.as_string();
        if (name == nullptr)
        {
            return type_error("the name of an asset or null");
        }
        if (names == nullptr)
        {
            return std::unexpected{
                JsonError{.message = std::format("cannot load \"{}\" without assets", *name)}};
        }
        const std::optional<T> handle = names->load(*name, Tag{});
        if (!handle)
        {
            return std::unexpected{JsonError{.message = std::format("cannot load \"{}\"", *name)}};
        }
        value = *handle;
    }
    else if constexpr (IsVector<T>::value)
    {
        const Json::Array* elements = json.as_array();
        if (elements == nullptr)
        {
            return type_error("an array");
        }
        value.clear();
        value.reserve(elements->size());
        for (std::size_t index = 0; index < elements->size(); ++index)
        {
            auto& element = value.emplace_back();
            if (std::expected<void, JsonError> result =
                    read_json((*elements)[index], element, names);
                !result)
            {
                return std::unexpected{
                    prefix_path(std::move(result.error()), std::to_string(index))};
            }
        }
    }
    else if constexpr (std::is_aggregate_v<T>)
    {
        const Json::Object* members = json.as_object();
        if (members == nullptr)
        {
            return type_error("an object");
        }
        for (const auto& [name, member] : *members)
        {
            bool is_known = false;
            std::expected<void, JsonError> result{};
            for_each_field(value,
                           [&](std::string_view field_name, auto& field)
                           {
                               if (!is_known && field_name == name)
                               {
                                   is_known = true;
                                   result = read_json(member, field, names);
                               }
                           });
            if (!is_known)
            {
                return std::unexpected{JsonError{
                    .message = std::format("{} has no member \"{}\"", type_name<T>(), name)}};
            }
            if (!result)
            {
                return std::unexpected{prefix_path(std::move(result.error()), name)};
            }
        }
    }
    else
    {
        static_assert(false, "this type cannot be read from JSON");
    }
    return {};
}

} // namespace ember
