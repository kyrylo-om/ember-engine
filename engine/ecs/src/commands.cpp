module ember.ecs;

import std;

namespace ember::ecs
{

Commands::Commands(World& world) : m_world{&world}
{
}

Commands::~Commands() = default;

Entity Commands::create()
{
    // Reserving changes the entity list of the world, so it is done under the same lock.
    const std::scoped_lock lock{m_mutex};
    const Entity entity = m_world->reserve_entity();
    m_operations.emplace_back([entity](World& world) { world.activate(entity); });
    return entity;
}

void Commands::destroy(Entity entity)
{
    record([entity](World& world) { world.destroy(entity); });
}

void Commands::record(std::move_only_function<void(World&)> operation)
{
    const std::scoped_lock lock{m_mutex};
    m_operations.emplace_back(std::move(operation));
}

} // namespace ember::ecs
