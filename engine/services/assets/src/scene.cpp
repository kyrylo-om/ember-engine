module ember.assets;

import ember.common;
import ember.ecs;
import std;

namespace ember::assets
{

namespace
{

constexpr std::string_view entities_member = "entities";

// Gives the names of handles from an asset manager and loads assets through it. Saving only
// has a const manager, so loading is possible only when a mutable one is given.
class ManagerNames final : public AssetNames
{
public:
    ManagerNames(const AssetManager* reader, AssetManager* loader)
        : m_reader{reader}, m_loader{loader}
    {
    }

    std::optional<std::string> name_of(Handle<Texture> texture) const override
    {
        return name_from_manager(texture);
    }

    std::optional<std::string> name_of(Handle<Sound> sound) const override
    {
        return name_from_manager(sound);
    }

    std::optional<std::string> name_of(Handle<Music> music) const override
    {
        return name_from_manager(music);
    }

    std::optional<Handle<Texture>> load(std::string_view name, Texture) override
    {
        return m_loader == nullptr ? std::nullopt : to_optional(m_loader->load_texture(name));
    }

    std::optional<Handle<Sound>> load(std::string_view name, Sound) override
    {
        return m_loader == nullptr ? std::nullopt : to_optional(m_loader->load_sound(name));
    }

    std::optional<Handle<Music>> load(std::string_view name, Music) override
    {
        return m_loader == nullptr ? std::nullopt : to_optional(m_loader->load_music(name));
    }

private:
    const AssetManager* m_reader = nullptr;
    AssetManager* m_loader = nullptr;

    template <typename T>
    std::optional<std::string> name_from_manager(Handle<T> handle) const
    {
        if (m_reader == nullptr)
        {
            return std::nullopt;
        }
        const std::optional<std::string_view> name = m_reader->name_of(handle);
        return name ? std::optional<std::string>{*name} : std::nullopt;
    }

    template <typename T>
    static std::optional<T> to_optional(const std::expected<T, AssetError>& result)
    {
        return result ? std::optional<T>{*result} : std::nullopt;
    }
};

std::unexpected<JsonError> scene_error(std::string path, std::string message)
{
    return std::unexpected{JsonError{.path = std::move(path), .message = std::move(message)}};
}

std::string entity_path(std::size_t index)
{
    return std::format("{}.{}", entities_member, index);
}

} // namespace

std::string save_scene(const ecs::World& world)
{
    return save_scene(world, world.entities());
}

std::string save_scene(const ecs::World& world, std::span<const ecs::Entity> entities_to_save)
{
    const ecs::ComponentRegistry engine_components{};
    const auto* registry = world.try_resource<ecs::ComponentRegistry>();
    const ecs::ComponentRegistry& components = registry != nullptr ? *registry : engine_components;
    const ManagerNames names{world.try_resource<AssetManager>(), nullptr};

    Json::Array entities{};
    for (const ecs::Entity entity : entities_to_save)
    {
        Json::Object members{};
        for (const ecs::ComponentInfo& component : components.components())
        {
            if (component.has(world, entity))
            {
                members.emplace_back(std::string{component.name},
                                     component.to_json(world, entity, &names));
            }
        }
        if (!members.empty())
        {
            entities.emplace_back(std::move(members));
        }
    }

    Json::Object scene{};
    scene.emplace_back(std::string{entities_member}, Json{std::move(entities)});
    return Json{std::move(scene)}.dump() + '\n';
}

std::expected<std::vector<ecs::Entity>, JsonError> load_scene(ecs::World& world,
                                                              std::string_view text)
{
    std::expected<Json, JsonError> document = Json::parse(text);
    if (!document)
    {
        return std::unexpected{std::move(document.error())};
    }
    const Json* entities_json = document->find(entities_member);
    const Json::Array* entities = entities_json == nullptr ? nullptr : entities_json->as_array();
    if (entities == nullptr)
    {
        return scene_error({},
                           std::format("expected an object with an array \"{}\"", entities_member));
    }

    const ecs::ComponentRegistry engine_components{};
    const auto* registry = world.try_resource<ecs::ComponentRegistry>();
    const ecs::ComponentRegistry& components = registry != nullptr ? *registry : engine_components;
    AssetManager* manager = world.try_resource<AssetManager>();
    ManagerNames manager_names{manager, manager};
    AssetNames* names = manager != nullptr ? &manager_names : nullptr;

    std::vector<ecs::Entity> created{};
    created.reserve(entities->size());
    // A broken scene must not leave half of its entities in the world
    const auto fail = [&](std::unexpected<JsonError> error)
    {
        for (const ecs::Entity entity : created)
        {
            world.destroy(entity);
        }
        return error;
    };

    for (std::size_t index = 0; index < entities->size(); ++index)
    {
        const Json::Object* members = (*entities)[index].as_object();
        if (members == nullptr)
        {
            return fail(scene_error(entity_path(index), "expected an object"));
        }
        const ecs::Entity entity = world.create();
        created.push_back(entity);
        for (const auto& [name, value] : *members)
        {
            const ecs::ComponentInfo* component = components.find(name);
            if (component == nullptr)
            {
                return fail(scene_error(entity_path(index),
                                        std::format("no component \"{}\" is registered", name)));
            }
            if (std::expected<void, JsonError> result =
                    component->from_json(world, entity, value, names);
                !result)
            {
                const std::string component_path = std::format("{}.{}", entity_path(index), name);
                return fail(
                    scene_error(result.error().path.empty()
                                    ? component_path
                                    : std::format("{}.{}", component_path, result.error().path),
                                std::move(result.error().message)));
            }
        }
    }
    return created;
}

} // namespace ember::assets
