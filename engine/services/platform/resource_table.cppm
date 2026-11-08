export module ember.platform:resource_table;

import ember.common;
import std;

export namespace ember::platform
{

/// Stores resources of one kind and gives out handles to them.
///
/// Freeing a resource makes its handles stale: its slot can be reused, but with a new
/// generation, so an old handle never finds the new resource.
/// @tparam Tag Tag type of the handles, for example `Texture`.
/// @tparam Resource Type of the stored resources; must be movable.
template <typename Tag, typename Resource>
class ResourceTable
{
public:
    /// Stores a resource.
    /// @param resource The resource to store.
    /// @return Handle to the resource; never the null handle.
    [[nodiscard]] Handle<Tag> add(Resource resource)
    {
        if (m_free_slots.empty())
        {
            m_slots.emplace_back();
            m_free_slots.push_back(static_cast<std::uint32_t>(m_slots.size() - 1));
        }
        const std::uint32_t index = m_free_slots.back();
        m_free_slots.pop_back();
        Slot& slot = m_slots[index];
        slot.resource.emplace(std::move(resource));
        return {index, slot.generation};
    }

    /// Returns a stored resource.
    /// @param handle Handle to the resource.
    /// @return The resource, or nullptr for a null or stale handle.
    [[nodiscard]] Resource* find(Handle<Tag> handle)
    {
        return is_stored(handle) ? std::addressof(*m_slots[handle.index].resource) : nullptr;
    }

    /// Returns a stored resource.
    /// @param handle Handle to the resource.
    /// @return The resource, or nullptr for a null or stale handle.
    [[nodiscard]] const Resource* find(Handle<Tag> handle) const
    {
        return is_stored(handle) ? std::addressof(*m_slots[handle.index].resource) : nullptr;
    }

    /// Frees a resource and makes its handles stale.
    /// @param handle Handle to the resource. Nothing happens for a null or stale handle.
    void remove(Handle<Tag> handle)
    {
        if (!is_stored(handle))
        {
            return;
        }
        Slot& slot = m_slots[handle.index];
        slot.resource.reset();
        ++slot.generation;
        // Generation 0 belongs to the null handle, so it is skipped when the counter wraps.
        if (slot.generation == 0)
        {
            slot.generation = 1;
        }
        m_free_slots.push_back(handle.index);
    }

    /// Calls a function for every stored resource.
    /// @tparam Function Type of the function.
    /// @param function Function called with a reference to each resource.
    template <typename Function>
    void for_each(Function function)
    {
        for (Slot& slot : m_slots)
        {
            if (slot.resource)
            {
                function(*slot.resource);
            }
        }
    }

    /// Returns the number of stored resources.
    std::size_t size() const
    {
        return m_slots.size() - m_free_slots.size();
    }

private:
    struct Slot
    {
        std::optional<Resource> resource{};
        std::uint32_t generation = 1;
    };

    bool is_stored(Handle<Tag> handle) const
    {
        return handle.index < m_slots.size() &&
               m_slots[handle.index].generation == handle.generation &&
               m_slots[handle.index].resource.has_value();
    }

    std::vector<Slot> m_slots{};
    std::vector<std::uint32_t> m_free_slots{};
};

} // namespace ember::platform
