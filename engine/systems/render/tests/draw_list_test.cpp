#include <catch_amalgamated.hpp>

import ember.common;
import ember.ecs;
import ember.platform;
import ember.render;
import std;

using ember::Color;
using ember::Handle;
using ember::Texture;
using ember::Vec2;
using ember::render::CircleShape;
using ember::render::DrawList;
using ember::render::make_sprite_draw;
using ember::render::Shape;
using ember::render::SpriteDraw;

namespace
{

SpriteDraw sprite_with_texture(std::uint32_t index)
{
    return {Handle<Texture>{index, 1}, {}};
}

std::uint32_t texture_index(const ember::render::DrawItem& item)
{
    return std::get<SpriteDraw>(item.content).texture.index;
}

} // namespace

TEST_CASE("sorting orders items from the lowest layer to the highest")
{
    DrawList list{};
    list.add(sprite_with_texture(30), 3);
    list.add(sprite_with_texture(10), 1);
    list.add(sprite_with_texture(20), 2);

    list.sort();

    REQUIRE(list.items().size() == 3);
    CHECK(texture_index(list.items()[0]) == 10);
    CHECK(texture_index(list.items()[1]) == 20);
    CHECK(texture_index(list.items()[2]) == 30);
}

TEST_CASE("sprites of one layer keep the order they were added in")
{
    DrawList list{};
    list.add(sprite_with_texture(1), 0);
    list.add(sprite_with_texture(2), 0);
    list.add(sprite_with_texture(3), 0);

    list.sort();

    CHECK(texture_index(list.items()[0]) == 1);
    CHECK(texture_index(list.items()[1]) == 2);
    CHECK(texture_index(list.items()[2]) == 3);
}

TEST_CASE("within a layer sprites come before shapes")
{
    DrawList list{};
    list.add(Shape{CircleShape{}, Color::red, 0});
    list.add(sprite_with_texture(1), 0);

    list.sort();

    CHECK(std::holds_alternative<SpriteDraw>(list.items()[0].content));
    CHECK(std::holds_alternative<Shape>(list.items()[1].content));
}

TEST_CASE("a shape in a higher layer is drawn after a sprite in a lower one")
{
    DrawList list{};
    list.add(sprite_with_texture(1), 5);
    list.add(Shape{CircleShape{}, Color::red, 1});

    list.sort();

    CHECK(std::holds_alternative<Shape>(list.items()[0].content));
    CHECK(list.items()[1].layer == 5);
}

TEST_CASE("clearing removes all items")
{
    DrawList list{};
    list.add(sprite_with_texture(1), 0);

    list.clear();

    CHECK(list.items().empty());
}

TEST_CASE("a sprite draw takes its fields from the sprite and the transform")
{
    const ember::ecs::Sprite sprite{.texture = Handle<Texture>{4, 2},
                                    .source = {{1.0f, 2.0f}, {3.0f, 4.0f}},
                                    .tint = Color::green,
                                    .is_flipped_x = true};
    const ember::ecs::Transform transform{
        .position = {10.0f, 20.0f}, .rotation = 0.5f, .scale = {2.0f, 3.0f}};

    const SpriteDraw draw = make_sprite_draw(sprite, transform);

    CHECK(draw.texture == sprite.texture);
    CHECK(draw.draw.source == sprite.source);
    CHECK(draw.draw.position == Vec2{10.0f, 20.0f});
    CHECK(draw.draw.scale == Vec2{2.0f, 3.0f});
    CHECK(draw.draw.rotation == 0.5f);
    CHECK(draw.draw.tint == Color::green);
    CHECK(draw.draw.is_flipped_x);
    CHECK_FALSE(draw.draw.is_flipped_y);
}
