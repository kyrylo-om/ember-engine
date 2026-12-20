module ember.assets;

import std;

namespace ember::assets
{

namespace
{

std::optional<std::vector<std::byte>> read_file(const std::filesystem::path& path)
{
    std::error_code error{};
    const std::uintmax_t size = std::filesystem::file_size(path, error);
    std::ifstream file{path, std::ios::binary};
    if (error || !file)
    {
        return std::nullopt;
    }
    std::vector<std::byte> bytes(static_cast<std::size_t>(size));
    // istream reads chars; std::byte has the same size and char may alias any object
    file.read(reinterpret_cast<char*>(bytes.data()), static_cast<std::streamsize>(bytes.size()));
    if (!file)
    {
        return std::nullopt;
    }
    return bytes;
}

} // namespace

void AssetCatalog::add(std::string_view name, std::span<const std::byte> data)
{
    // The map keeps its own copy of the name, because the caller's text may not live long
    // enough. The bytes are not copied; the span only refers to them.
    m_files.insert_or_assign(std::string{name}, data);
    // A file read from disk under this name is replaced, so its contents are no longer needed
    if (const auto read = m_read_files.find(name); read != m_read_files.end())
    {
        m_read_files.erase(read);
    }
}

std::expected<void, AssetError> AssetCatalog::add_file(const std::filesystem::path& path,
                                                       std::string_view name)
{
    std::optional<std::vector<std::byte>> bytes = read_file(path);
    if (!bytes)
    {
        return std::unexpected{AssetError::CannotReadFile};
    }
    const std::string key = name.empty() ? path.filename().string() : std::string{name};
    std::vector<std::byte>& stored =
        m_read_files.insert_or_assign(key, *std::move(bytes)).first->second;
    m_files.insert_or_assign(key, std::span<const std::byte>{stored});
    return {};
}

std::expected<std::size_t, AssetError>
AssetCatalog::add_directory(const std::filesystem::path& folder)
{
    std::error_code error{};
    std::filesystem::recursive_directory_iterator entry{folder, error};
    if (error)
    {
        return std::unexpected{AssetError::CannotReadFile};
    }
    std::size_t count = 0;
    for (; entry != std::filesystem::recursive_directory_iterator{}; entry.increment(error))
    {
        if (error)
        {
            return std::unexpected{AssetError::CannotReadFile};
        }
        if (!entry->is_regular_file(error))
        {
            continue;
        }
        const std::string name = entry->path().lexically_relative(folder).generic_string();
        if (std::expected<void, AssetError> added = add_file(entry->path(), name); !added)
        {
            return std::unexpected{added.error()};
        }
        ++count;
    }
    if (error)
    {
        return std::unexpected{AssetError::CannotReadFile};
    }
    return count;
}

std::optional<std::span<const std::byte>> AssetCatalog::find(std::string_view name) const
{
    const auto found = m_files.find(name);
    if (found == m_files.end())
    {
        return std::nullopt;
    }
    return found->second;
}

std::optional<std::string_view> AssetCatalog::find_text(std::string_view name) const
{
    const std::optional<std::span<const std::byte>> data = find(name);
    if (!data)
    {
        return std::nullopt;
    }
    // Text is stored as bytes; char may alias any object, so reading them as chars is allowed
    return std::string_view{reinterpret_cast<const char*>(data->data()), data->size()};
}

bool AssetCatalog::contains(std::string_view name) const
{
    return m_files.contains(name);
}

std::size_t AssetCatalog::size() const
{
    return m_files.size();
}

} // namespace ember::assets
