#include <catch_amalgamated.hpp>

import ember.common;
import ember.platform;
import std;

using ember::Vec2;
using ember::platform::Input;
using ember::platform::Key;
using ember::platform::MouseButton;

TEST_CASE("a key is pressed only in the frame it goes down")
{
    Input input{};

    input.begin_frame();
    input.set_key_down(Key::A, true);
    CHECK(input.is_key_pressed(Key::A));
    CHECK(input.is_key_down(Key::A));

    input.begin_frame();
    input.set_key_down(Key::A, true);
    CHECK_FALSE(input.is_key_pressed(Key::A));
    CHECK(input.is_key_down(Key::A));
}

TEST_CASE("a key is released only in the frame it goes up")
{
    Input input{};
    input.set_key_down(Key::A, true);

    input.begin_frame();
    input.set_key_down(Key::A, false);
    CHECK(input.is_key_released(Key::A));

    input.begin_frame();
    input.set_key_down(Key::A, false);
    CHECK_FALSE(input.is_key_released(Key::A));
}

TEST_CASE("mouse buttons report down, pressed and released")
{
    Input input{};

    input.begin_frame();
    input.set_mouse_down(MouseButton::Right, true);
    CHECK(input.is_mouse_down(MouseButton::Right));
    CHECK(input.is_mouse_pressed(MouseButton::Right));
    CHECK_FALSE(input.is_mouse_down(MouseButton::Left));

    input.begin_frame();
    input.set_mouse_down(MouseButton::Right, false);
    CHECK(input.is_mouse_released(MouseButton::Right));
}

TEST_CASE("mouse movement is the difference to the previous frame")
{
    Input input{};
    input.set_mouse_position({10.0f, 20.0f});

    input.begin_frame();
    input.set_mouse_position({13.0f, 16.0f});
    CHECK(input.mouse_position() == Vec2{13.0f, 16.0f});
    CHECK(input.mouse_delta() == Vec2{3.0f, -4.0f});

    input.begin_frame();
    CHECK(input.mouse_delta() == Vec2{});
}

TEST_CASE("wheel and text last for one frame")
{
    Input input{};
    input.add_mouse_wheel(1.0f);
    input.add_mouse_wheel(0.5f);
    input.add_text("a");
    input.add_text("b");
    CHECK(input.mouse_wheel() == 1.5f);
    CHECK(input.text() == "ab");

    input.begin_frame();
    CHECK(input.mouse_wheel() == 0.0f);
    CHECK(input.text().empty());
}

TEST_CASE("an action is down while any of its bindings is down")
{
    Input input{};
    input.bind("jump", Key::Space);
    input.bind("jump", MouseButton::Left);
    CHECK_FALSE(input.is_action_down("jump"));

    input.set_key_down(Key::Space, true);
    CHECK(input.is_action_down("jump"));

    input.set_key_down(Key::Space, false);
    input.set_mouse_down(MouseButton::Left, true);
    CHECK(input.is_action_down("jump"));
}

TEST_CASE("an action stays held when one binding is swapped for another")
{
    Input input{};
    input.bind("jump", Key::Space);
    input.bind("jump", Key::W);
    input.set_key_down(Key::Space, true);

    input.begin_frame();
    input.set_key_down(Key::Space, false);
    input.set_key_down(Key::W, true);

    CHECK_FALSE(input.is_action_pressed("jump"));
    CHECK_FALSE(input.is_action_released("jump"));
    CHECK(input.is_action_down("jump"));
}

TEST_CASE("an action reports pressed and released once")
{
    Input input{};
    input.bind("jump", Key::Space);

    input.begin_frame();
    input.set_key_down(Key::Space, true);
    CHECK(input.is_action_pressed("jump"));

    input.begin_frame();
    input.set_key_down(Key::Space, true);
    CHECK_FALSE(input.is_action_pressed("jump"));

    input.begin_frame();
    input.set_key_down(Key::Space, false);
    CHECK(input.is_action_released("jump"));
}

TEST_CASE("an action without bindings is never down")
{
    Input input{};
    input.bind("jump", Key::Space);
    input.set_key_down(Key::Space, true);
    input.unbind("jump");

    CHECK_FALSE(input.is_action_down("jump"));
    CHECK_FALSE(input.is_action_down("unknown"));
}

TEST_CASE("an axis combines two opposite actions")
{
    Input input{};
    input.bind("left", Key::A);
    input.bind("right", Key::D);
    CHECK(input.axis("left", "right") == 0.0f);

    input.set_key_down(Key::A, true);
    CHECK(input.axis("left", "right") == -1.0f);

    input.set_key_down(Key::D, true);
    CHECK(input.axis("left", "right") == 0.0f);

    input.set_key_down(Key::A, false);
    CHECK(input.axis("left", "right") == 1.0f);
}
