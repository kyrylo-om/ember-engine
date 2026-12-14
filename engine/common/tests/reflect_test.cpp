#include <catch_amalgamated.hpp>

import ember.common;
import std;

namespace
{

struct Body
{
    ember::Vec2 position{};
    float mass = 1.0f;
    bool is_static = false;
};

struct Empty
{
};

template <typename T>
struct Wrapper
{
    T value{};
};

using BodyAlias = Body;

enum class Shape
{
    Box,
    Circle,
    Capsule = 7
};

} // namespace

TEST_CASE("type names have no namespaces")
{
    STATIC_CHECK(ember::type_name<Body>() == "Body");
    STATIC_CHECK(ember::type_name<ember::Vec2>() == "Vec2");
}

TEST_CASE("type names ignore references, const and aliases")
{
    STATIC_CHECK(ember::type_name<const Body&>() == "Body");
    STATIC_CHECK(ember::type_name<BodyAlias>() == "Body");
}

TEST_CASE("a template specialization is named after its template")
{
    STATIC_CHECK(ember::type_name<Wrapper<int>>() == "Wrapper");
    STATIC_CHECK(ember::type_name<ember::Handle<ember::Texture>>() == "Handle");
}

TEST_CASE("a type without a name of its own is named as written")
{
    STATIC_CHECK(ember::type_name<int>() == "int");
}

TEST_CASE("fields are visited in declaration order with their names")
{
    Body body{};
    std::vector<std::string_view> names{};

    ember::for_each_field(body, [&](std::string_view name, auto&) { names.push_back(name); });

    CHECK(names == std::vector<std::string_view>{"position", "mass", "is_static"});
}

TEST_CASE("visited fields can be changed")
{
    ember::Vec2 vector{1.0f, 2.0f};

    ember::for_each_field(vector, [](std::string_view, float& value) { value *= 2.0f; });

    CHECK(vector == ember::Vec2{2.0f, 4.0f});
}

TEST_CASE("fields of a const object are passed as const references")
{
    const Body body{};
    bool are_all_const = true;

    ember::for_each_field(body, [&]<typename Field>(std::string_view, Field&)
                          { are_all_const = are_all_const && std::is_const_v<Field>; });

    CHECK(are_all_const);
}

TEST_CASE("a nested aggregate is passed as one field")
{
    Body body{.position = {3.0f, 4.0f}};
    ember::Vec2 position{};

    ember::for_each_field(body,
                          [&]<typename Field>(std::string_view, const Field& value)
                          {
                              if constexpr (std::is_same_v<Field, ember::Vec2>)
                              {
                                  position = value;
                              }
                          });

    CHECK(position == ember::Vec2{3.0f, 4.0f});
}

TEST_CASE("the visitor is not called for an aggregate without fields")
{
    Empty empty{};
    int calls = 0;

    ember::for_each_field(empty, [&](std::string_view, auto&) { ++calls; });

    CHECK(calls == 0);
}

TEST_CASE("fields can be visited at compile time")
{
    constexpr float sum = []
    {
        ember::Vec2 vector{1.0f, 2.0f};
        float total = 0.0f;
        ember::for_each_field(vector, [&](std::string_view, float value) { total += value; });
        return total;
    }();

    STATIC_CHECK(sum == 3.0f);
}

TEST_CASE("enumerators are converted to their names")
{
    CHECK(ember::enum_to_string(Shape::Box) == "Box");
    CHECK(ember::enum_to_string(Shape::Capsule) == "Capsule");
    STATIC_CHECK(ember::enum_to_string(Shape::Circle) == "Circle");
}

TEST_CASE("a value that is no enumerator has no name")
{
    CHECK_FALSE(ember::enum_to_string(static_cast<Shape>(3)).has_value());
}

TEST_CASE("names are converted to enumerators")
{
    CHECK(ember::enum_from_string<Shape>("Circle") == Shape::Circle);
    CHECK(ember::enum_from_string<Shape>("Capsule") == Shape::Capsule);
    STATIC_CHECK(ember::enum_from_string<Shape>("Box") == Shape::Box);
}

TEST_CASE("an unknown name gives no enumerator")
{
    CHECK_FALSE(ember::enum_from_string<Shape>("Triangle").has_value());
    CHECK_FALSE(ember::enum_from_string<Shape>("circle").has_value());
    CHECK_FALSE(ember::enum_from_string<Shape>("").has_value());
}
