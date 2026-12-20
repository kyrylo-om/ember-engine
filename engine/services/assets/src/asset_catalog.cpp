module ember.assets;

import std;

namespace ember::assets
{

void AssetCatalog::add(std::string_view name, std::span<const std::byte> data)
{
    // The map keeps its own copy of the name, because the caller's text may not live long
    // enough. The bytes are not copied; the span only refers to them.
    m_files.insert_or_assign(std::string{name}, data);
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
