export module ember.assets:asset_catalog;

import std;

export namespace ember::assets
{

/// Reasons why an asset cannot be loaded.
enum class AssetError
{
    /// No file with this name is registered in the catalog.
    NotFound,
    /// The file is corrupt or its format is not supported.
    InvalidData,
    /// A texture or a font is asked for, but there is no `platform::Graphics`.
    GraphicsUnavailable,
    /// A sound or music is asked for, but there is no `platform::Audio`.
    AudioUnavailable,
    /// A file or folder on disk does not exist or cannot be read.
    CannotReadFile
};

/// Names of files and their contents, from files embedded into the executable or read from
/// disk.
///
/// A game that ships as one executable embeds every file with `#embed` and registers it under
/// its file name. The extension of the name tells the asset manager the format of the file:
///
/// ```
/// constexpr unsigned char girl_png[] = {
/// #embed "assets/girl.png"
/// };
/// catalog.add("girl.png", std::as_bytes(std::span{girl_png}));
/// ```
///
/// Files can also be read from disk at run time, for example while assets are being made or
/// for levels a player edits: `catalog.add_directory("assets")` registers "assets/girl.png"
/// as "girl.png". Both kinds of files are loaded the same way afterwards.
/// @note Embedded files are stored as views of their bytes, not copies, so the bytes must live
/// as long as the catalog; arrays filled by `#embed` at namespace scope live for the whole
/// program. Files read from disk are owned by the catalog.
class AssetCatalog
{
public:
    /// Creates a catalog without files.
    AssetCatalog() = default;
    ~AssetCatalog() = default;

    // A copy would refer to the file contents owned by the original
    AssetCatalog(const AssetCatalog&) = delete;
    AssetCatalog& operator=(const AssetCatalog&) = delete;
    AssetCatalog(AssetCatalog&&) noexcept = default;
    AssetCatalog& operator=(AssetCatalog&&) noexcept = default;

    /// Registers a file, replacing the file registered under the same name.
    /// @param name Name of the file with its extension, for example "girl.png".
    /// @param data Contents of the file.
    void add(std::string_view name, std::span<const std::byte> data);

    /// Reads a file from disk and registers it, replacing the file registered under the same
    /// name.
    /// @param path Path of the file, absolute or relative to the current folder.
    /// @param name Name to register the file under; if empty, the file name of the path, for
    /// example "girl.png" for "assets/girl.png".
    /// @return Nothing, or `AssetError::CannotReadFile` if the file cannot be read.
    [[nodiscard]] std::expected<void, AssetError> add_file(const std::filesystem::path& path,
                                                           std::string_view name = {});

    /// Reads all files of a folder and its subfolders from disk and registers them under their
    /// paths relative to the folder, with '/' between folder names, for example
    /// "sprites/girl.png". Replaces files registered under the same names.
    /// @param folder Path of the folder, absolute or relative to the current folder.
    /// @return Number of files read, or `AssetError::CannotReadFile` if the folder or one of
    /// its files cannot be read. Files read before the error stay registered.
    [[nodiscard]] std::expected<std::size_t, AssetError>
    add_directory(const std::filesystem::path& folder);

    /// Returns the contents of a file.
    /// @param name Name under which the file is registered.
    /// @return The contents, or nothing if no file is registered under this name.
    [[nodiscard]] std::optional<std::span<const std::byte>> find(std::string_view name) const;

    /// Returns the contents of a text file, such as a scene.
    /// @param name Name under which the file is registered.
    /// @return The contents as text, or nothing if no file is registered under this name.
    [[nodiscard]] std::optional<std::string_view> find_text(std::string_view name) const;

    /// Returns true if a file is registered under the name.
    bool contains(std::string_view name) const;

    /// Returns the number of registered files.
    std::size_t size() const;

private:
    // std::less<> lets the map look up a std::string_view without creating a std::string.
    std::map<std::string, std::span<const std::byte>, std::less<>> m_files{};
    // Contents of the files read from disk, which m_files refers to. A vector keeps its bytes
    // in place when the map rebalances or the catalog is moved.
    std::map<std::string, std::vector<std::byte>, std::less<>> m_read_files{};
};

} // namespace ember::assets
