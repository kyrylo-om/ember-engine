#include <catch_amalgamated.hpp>

import ember.assets;
import std;

using ember::assets::AssetCatalog;
using ember::assets::AssetError;

namespace
{

constexpr std::array girl_png{std::byte{1}, std::byte{2}, std::byte{3}};
constexpr std::array other_png{std::byte{4}, std::byte{5}};
constexpr std::array jump_wav{std::byte{6}};

// A folder of its own in the temporary folder, removed with everything in it at the end.
class TemporaryFolder
{
public:
    TemporaryFolder()
        : m_path{std::filesystem::temp_directory_path() /
                 std::format("ember_catalog_test_{}", std::random_device{}())}
    {
        std::filesystem::create_directories(m_path);
    }
    ~TemporaryFolder()
    {
        std::error_code error{};
        std::filesystem::remove_all(m_path, error);
    }
    TemporaryFolder(const TemporaryFolder&) = delete;
    TemporaryFolder& operator=(const TemporaryFolder&) = delete;
    TemporaryFolder(TemporaryFolder&&) = delete;
    TemporaryFolder& operator=(TemporaryFolder&&) = delete;

    const std::filesystem::path& path() const
    {
        return m_path;
    }

    // Writes a file with the given text, creating the folders it is in.
    std::filesystem::path write(const std::filesystem::path& relative, std::string_view text) const
    {
        const std::filesystem::path file = m_path / relative;
        std::filesystem::create_directories(file.parent_path());
        std::ofstream{file, std::ios::binary} << text;
        return file;
    }

private:
    std::filesystem::path m_path{};
};

std::string text_of(const AssetCatalog& catalog, std::string_view name)
{
    const std::optional<std::string_view> text = catalog.find_text(name);
    REQUIRE(text.has_value());
    return std::string{*text};
}

} // namespace

TEST_CASE("an empty catalog contains no files")
{
    const AssetCatalog catalog;

    CHECK(catalog.size() == 0);
    CHECK_FALSE(catalog.contains("girl.png"));
    CHECK_FALSE(catalog.find("girl.png").has_value());
}

TEST_CASE("a file is found with the same bytes, which are not copied")
{
    AssetCatalog catalog;
    catalog.add("girl.png", girl_png);

    const auto found = catalog.find("girl.png");

    REQUIRE(found.has_value());
    CHECK(found->data() == girl_png.data());
    CHECK(found->size() == girl_png.size());
    CHECK(catalog.contains("girl.png"));
}

TEST_CASE("adding a file under a name that is taken replaces it")
{
    AssetCatalog catalog;
    catalog.add("girl.png", girl_png);

    catalog.add("girl.png", other_png);

    REQUIRE(catalog.find("girl.png").has_value());
    CHECK(catalog.find("girl.png")->data() == other_png.data());
    CHECK(catalog.size() == 1);
}

TEST_CASE("names are compared exactly")
{
    AssetCatalog catalog;
    catalog.add("girl.png", girl_png);

    CHECK_FALSE(catalog.contains("Girl.png"));
    CHECK_FALSE(catalog.contains("girl"));
    CHECK_FALSE(catalog.contains("girl.png "));
}

TEST_CASE("every file of a catalog is counted and found separately")
{
    AssetCatalog catalog;
    catalog.add("girl.png", girl_png);
    catalog.add("other.png", other_png);
    catalog.add("jump.wav", jump_wav);

    CHECK(catalog.size() == 3);
    CHECK(catalog.find("girl.png")->data() == girl_png.data());
    CHECK(catalog.find("other.png")->data() == other_png.data());
    CHECK(catalog.find("jump.wav")->data() == jump_wav.data());
}

TEST_CASE("a file read from disk is registered under its file name")
{
    const TemporaryFolder folder;
    const std::filesystem::path path = folder.write("level.json", "{}");
    AssetCatalog catalog;

    REQUIRE(catalog.add_file(path).has_value());

    CHECK(text_of(catalog, "level.json") == "{}");
    CHECK(catalog.size() == 1);
}

TEST_CASE("a file read from disk can be registered under another name")
{
    const TemporaryFolder folder;
    const std::filesystem::path path = folder.write("draft.json", "[1]");
    AssetCatalog catalog;

    REQUIRE(catalog.add_file(path, "level.json").has_value());

    CHECK(text_of(catalog, "level.json") == "[1]");
    CHECK_FALSE(catalog.contains("draft.json"));
}

TEST_CASE("an empty file read from disk is registered")
{
    const TemporaryFolder folder;
    AssetCatalog catalog;

    REQUIRE(catalog.add_file(folder.write("empty.txt", "")).has_value());

    CHECK(text_of(catalog, "empty.txt").empty());
}

TEST_CASE("a file that cannot be read is reported")
{
    const TemporaryFolder folder;
    AssetCatalog catalog;

    CHECK(catalog.add_file(folder.path() / "missing.png").error() == AssetError::CannotReadFile);
    CHECK(catalog.add_file(folder.path()).error() == AssetError::CannotReadFile);
    CHECK(catalog.size() == 0);
}

TEST_CASE("a folder is read with the relative paths of its files as names")
{
    const TemporaryFolder folder;
    folder.write("girl.png", "girl");
    folder.write("sprites/enemies/slime.png", "slime");
    folder.write("levels/1.json", "{}");
    std::filesystem::create_directories(folder.path() / "empty");
    AssetCatalog catalog;

    const std::expected<std::size_t, AssetError> count = catalog.add_directory(folder.path());

    REQUIRE(count.has_value());
    CHECK(*count == 3);
    CHECK(catalog.size() == 3);
    CHECK(text_of(catalog, "girl.png") == "girl");
    CHECK(text_of(catalog, "sprites/enemies/slime.png") == "slime");
    CHECK(text_of(catalog, "levels/1.json") == "{}");
}

TEST_CASE("a folder that does not exist is reported")
{
    const TemporaryFolder folder;
    AssetCatalog catalog;

    CHECK(catalog.add_directory(folder.path() / "missing").error() == AssetError::CannotReadFile);
}

TEST_CASE("files from disk and embedded files replace each other by name")
{
    const TemporaryFolder folder;
    AssetCatalog catalog;
    catalog.add("girl.png", girl_png);

    REQUIRE(catalog.add_file(folder.write("girl.png", "from disk")).has_value());
    CHECK(text_of(catalog, "girl.png") == "from disk");

    catalog.add("girl.png", other_png);
    CHECK(catalog.find("girl.png")->data() == other_png.data());
    CHECK(catalog.size() == 1);
}

TEST_CASE("files read from disk stay valid when the catalog is moved")
{
    const TemporaryFolder folder;
    AssetCatalog catalog;
    REQUIRE(catalog.add_file(folder.write("a.txt", "first")).has_value());
    const std::byte* data = catalog.find("a.txt")->data();

    const AssetCatalog moved{std::move(catalog)};

    CHECK(moved.find("a.txt")->data() == data);
    CHECK(text_of(moved, "a.txt") == "first");
}
