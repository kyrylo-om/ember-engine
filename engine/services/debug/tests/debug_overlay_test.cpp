#include <catch_amalgamated.hpp>

import ember.core;
import ember.debug;
import ember.ecs;
import std;

using ember::core::LogLevel;
using ember::core::write_log;
using ember::debug::DebugOverlay;
using ember::debug::LogLine;

TEST_CASE("the overlay starts hidden and without a selection")
{
    const DebugOverlay overlay{10};

    CHECK_FALSE(overlay.is_visible());
    CHECK(overlay.selected_entity() == ember::ecs::null_entity);
}

TEST_CASE("the overlay keeps log messages")
{
    const DebugOverlay overlay{10};

    write_log(LogLevel::Warning, "careful");

    const std::vector<LogLine> lines = overlay.log_lines();
    REQUIRE(lines.size() == 1);
    CHECK(lines[0].level == LogLevel::Warning);
    CHECK(lines[0].message == "careful");
}

TEST_CASE("the oldest log messages are dropped at the limit")
{
    const DebugOverlay overlay{2};

    write_log(LogLevel::Info, "first");
    write_log(LogLevel::Info, "second");
    write_log(LogLevel::Info, "third");

    const std::vector<LogLine> lines = overlay.log_lines();
    REQUIRE(lines.size() == 2);
    CHECK(lines[0].message == "second");
    CHECK(lines[1].message == "third");
}

TEST_CASE("a moved overlay keeps receiving log messages")
{
    DebugOverlay overlay{10};
    const DebugOverlay moved{std::move(overlay)};

    write_log(LogLevel::Info, "after the move");

    CHECK(moved.log_lines().size() == 1);
}

TEST_CASE("a destroyed overlay stops receiving log messages")
{
    {
        const DebugOverlay overlay{10};
    }

    write_log(LogLevel::Info, "nobody listens");

    const DebugOverlay later{10};
    CHECK(later.log_lines().empty());
}

TEST_CASE("selecting an entity is remembered")
{
    DebugOverlay overlay{10};
    const ember::ecs::Entity entity{3, 1};

    overlay.select(entity);

    CHECK(overlay.selected_entity() == entity);
}

TEST_CASE("hiding the overlay takes the focus from the console")
{
    DebugOverlay overlay{10};
    overlay.set_visible(true);
    CHECK(overlay.is_visible());

    overlay.set_visible(false);

    CHECK_FALSE(overlay.is_visible());
    CHECK_FALSE(overlay.is_console_focused());
}

TEST_CASE("the UI scale starts at one and ignores factors that are not positive")
{
    DebugOverlay overlay{10};
    CHECK(overlay.ui_scale() == 1.0f);

    overlay.set_ui_scale(2.0f);
    overlay.set_ui_scale(0.0f);
    overlay.set_ui_scale(-1.0f);

    CHECK(overlay.ui_scale() == 2.0f);
}

TEST_CASE("the outlines of colliders can be turned off")
{
    DebugOverlay overlay{10};
    CHECK(overlay.are_colliders_outlined());

    overlay.set_colliders_outlined(false);

    CHECK_FALSE(overlay.are_colliders_outlined());
}
