module ember.core;

import ember.ecs;
import std;

namespace ember::core
{

namespace
{

std::size_t stage_index(Stage stage)
{
    return static_cast<std::size_t>(stage);
}

bool contains_any(const std::vector<std::type_index>& types,
                  const std::vector<std::type_index>& others)
{
    return std::ranges::any_of(types, [&others](std::type_index type)
                               { return std::ranges::contains(others, type); });
}

} // namespace

bool Access::conflicts_with(const Access& other) const
{
    return contains_any(m_writes, other.m_writes) || contains_any(m_writes, other.m_reads) ||
           contains_any(m_reads, other.m_writes);
}

Scheduler::Scheduler(std::size_t worker_threads)
{
    if (worker_threads != 1)
    {
        m_threads.emplace(worker_threads);
    }
}

Scheduler::~Scheduler() = default;

void Scheduler::add_system(Stage stage, std::string_view name, System system)
{
    contract_assert(system != nullptr);
    m_systems[stage_index(stage)].emplace_back(std::string{name}, std::move(system));
    update_batches(stage_index(stage));
}

void Scheduler::add_system(Stage stage, std::string_view name, System system, Access access)
{
    contract_assert(system != nullptr);
    m_systems[stage_index(stage)].emplace_back(std::string{name}, std::move(system),
                                               std::move(access));
    update_batches(stage_index(stage));
}

void Scheduler::run_stage(Stage stage, ecs::World& world)
{
    std::vector<NamedSystem>& systems = m_systems[stage_index(stage)];
    const auto run_system = [&systems, &world](std::size_t position)
    {
        NamedSystem& entry = systems[position];
        try
        {
            entry.system(world);
        }
        catch (const std::exception& error)
        {
            log_error("System '{}' failed: {}", entry.name, error.what());
            throw;
        }
    };

    if (!m_threads.has_value())
    {
        for (std::size_t position = 0; position < systems.size(); ++position)
        {
            run_system(position);
        }
    }
    else
    {
        for (const Batch& batch : m_batches[stage_index(stage)])
        {
            m_threads->for_each_index(batch.size(), [&batch, &run_system](std::size_t index)
                                      { run_system(batch[index]); });
        }
    }
    world.apply_commands();
}

void Scheduler::update_batches(std::size_t stage)
{
    const std::vector<NamedSystem>& systems = m_systems[stage];
    std::vector<Batch>& batches = m_batches[stage];
    batches.clear();

    // Only neighbouring systems are grouped and never reordered, so a system still runs
    // after every system added before it that it conflicts with.
    for (std::size_t position = 0; position < systems.size(); ++position)
    {
        const std::optional<Access>& access = systems[position].access;
        const bool joins_last_batch =
            access.has_value() && !batches.empty() &&
            std::ranges::all_of(batches.back(),
                                [&systems, &access](std::size_t member)
                                {
                                    const std::optional<Access>& other = systems[member].access;
                                    return other.has_value() && !access->conflicts_with(*other);
                                });
        if (joins_last_batch)
        {
            batches.back().push_back(position);
        }
        else
        {
            batches.push_back({position});
        }
    }
}

std::size_t Scheduler::system_count(Stage stage) const
{
    return m_systems[stage_index(stage)].size();
}

} // namespace ember::core
