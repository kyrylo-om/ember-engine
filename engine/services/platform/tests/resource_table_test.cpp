#include <catch_amalgamated.hpp>

import ember.common;
import ember.platform;
import std;

using ember::Handle;
using ember::Texture;

namespace
{

using Table = ember::platform::ResourceTable<Texture, std::string>;

} // namespace

TEST_CASE("an added resource is found by its handle")
{
    Table table{};
    const Handle<Texture> handle = table.add("first");

    REQUIRE(table.find(handle) != nullptr);
    CHECK(*table.find(handle) == "first");
    CHECK(table.size() == 1);
}

TEST_CASE("the null handle finds nothing")
{
    Table table{};
    [[maybe_unused]] const Handle<Texture> handle = table.add("first");

    CHECK(table.find(Handle<Texture>{}) == nullptr);
}

TEST_CASE("a handle to a removed resource is stale")
{
    Table table{};
    const Handle<Texture> handle = table.add("first");

    table.remove(handle);

    CHECK(table.find(handle) == nullptr);
    CHECK(table.size() == 0);
}

TEST_CASE("a stale handle does not find the resource that reuses its slot")
{
    Table table{};
    const Handle<Texture> old_handle = table.add("first");
    table.remove(old_handle);

    const Handle<Texture> new_handle = table.add("second");

    CHECK(new_handle.index == old_handle.index);
    CHECK(table.find(old_handle) == nullptr);
    CHECK(*table.find(new_handle) == "second");
}

TEST_CASE("removing with a stale handle keeps the new resource")
{
    Table table{};
    const Handle<Texture> old_handle = table.add("first");
    table.remove(old_handle);
    const Handle<Texture> new_handle = table.add("second");

    table.remove(old_handle);

    CHECK(*table.find(new_handle) == "second");
    CHECK(table.size() == 1);
}

TEST_CASE("for_each visits only the stored resources")
{
    Table table{};
    [[maybe_unused]] const Handle<Texture> first = table.add("first");
    const Handle<Texture> second = table.add("second");
    [[maybe_unused]] const Handle<Texture> third = table.add("third");
    table.remove(second);

    std::vector<std::string> visited{};
    table.for_each([&visited](const std::string& resource) { visited.push_back(resource); });

    CHECK(visited == std::vector<std::string>{"first", "third"});
}
