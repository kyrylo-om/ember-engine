// Running commands needs an ecs::World, so execute() and run_pending() are not covered here.
#include <catch_amalgamated.hpp>

import ember.debug;
import ember.ecs;
import std;

using ember::debug::CommandResult;
using ember::debug::Console;
using ember::debug::split_command_line;

namespace
{

CommandResult do_nothing(ember::ecs::World&, std::span<const std::string_view>)
{
    return std::string{};
}

} // namespace

TEST_CASE("a command line is split at spaces")
{
    CHECK(split_command_line("inspect player") ==
          std::vector<std::string_view>{"inspect", "player"});
}

TEST_CASE("repeated and surrounding spaces make no empty words")
{
    CHECK(split_command_line("  a   b ") == std::vector<std::string_view>{"a", "b"});
}

TEST_CASE("a blank line has no words")
{
    CHECK(split_command_line("").empty());
    CHECK(split_command_line("   ").empty());
}

TEST_CASE("commands are listed sorted by name")
{
    Console console{};
    console.add_command("zoom", "z", do_nothing);
    console.add_command("add", "a", do_nothing);

    const auto commands = console.commands();

    REQUIRE(commands.size() == 2);
    CHECK(commands[0].name == "add");
    CHECK(commands[0].description == "a");
    CHECK(commands[1].name == "zoom");
}

TEST_CASE("adding a command with the same name replaces it")
{
    Console console{};
    console.add_command("run", "first", do_nothing);
    console.add_command("run", "second", do_nothing);

    const auto commands = console.commands();

    REQUIRE(commands.size() == 1);
    CHECK(commands[0].description == "second");
}

TEST_CASE("the terminal reader can be started and stopped repeatedly")
{
    Console console{};
    console.start_terminal();
    console.start_terminal();
    console.stop_terminal();
    console.start_terminal();
    console.stop_terminal();
}

TEST_CASE("a moved console keeps its commands and its reader")
{
    Console console{};
    console.add_command("run", "first", do_nothing);
    console.start_terminal();

    const Console moved{std::move(console)};

    CHECK(moved.commands().size() == 1);
}
