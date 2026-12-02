export module ember.core:scheduler;

import :thread_pool;
import ember.ecs;
import std;

export namespace ember::core
{

/// Parts of a frame in which systems run, listed in the order they run.
///
/// `Startup` and `Shutdown` run once, all other stages run every frame.
enum class Stage
{
    /// Once, before the first frame: creating the window, loading assets and scenes.
    Startup,
    /// Start of the frame: reading input.
    PreUpdate,
    /// Zero or several times per frame with a fixed time step: physics.
    FixedUpdate,
    /// Once per frame: game logic, particle simulation.
    Update,
    /// After the game logic: camera movement, cleanup.
    PostUpdate,
    /// Preparing to draw: starting the frame image.
    PreRender,
    /// Drawing the world: sprites, particles, debug overlay.
    Render,
    /// Finishing the frame: showing the image on the screen.
    PostRender,
    /// Once, after the last frame: releasing resources.
    Shutdown
};

/// A system: a function that runs over the world once every time its stage runs.
using System = std::move_only_function<void(ecs::World& world)>;

/// The components and resources that a system reads and writes.
///
/// The scheduler runs systems with declared access in parallel when they do not conflict:
/// two systems conflict when one of them writes a type that the other reads or writes.
/// Commands and the event bus can be used from parallel systems and are not declared.
///
/// ```cpp
/// app.add_system(Stage::Update, "move_spirits", move_spirits,
///                Access{}.reads<Time, Spirit>().writes<Transform>());
/// ```
class Access
{
public:
    /// Adds types that the system only reads.
    /// @tparam Ts Component or resource types.
    /// @return This access, so calls can be chained.
    template <typename... Ts>
    Access& reads();

    /// Adds types that the system changes.
    /// @tparam Ts Component or resource types.
    /// @return This access, so calls can be chained.
    template <typename... Ts>
    Access& writes();

    /// Returns true if the two systems must not run at the same time.
    /// @param other Access of the other system.
    bool conflicts_with(const Access& other) const;

private:
    std::vector<std::type_index> m_reads{};
    std::vector<std::type_index> m_writes{};
};

/// Stores the systems of every stage and runs them.
///
/// Systems of a stage run in the order they were added. Deferred commands recorded by the
/// systems are applied to the world after each stage, so the next stage sees their result.
///
/// With worker threads, neighbouring systems that declare their `Access` and do not conflict
/// form a batch and run in parallel. A system that conflicts with the batch starts the next
/// one, so it still runs after the systems added before it. A system without declared access
/// runs alone.
/// @note A system must not add systems to the scheduler that is running it.
class Scheduler
{
public:
    /// Creates a scheduler without systems.
    /// @param worker_threads Number of threads that run parallel systems; 0 uses one per
    /// hardware thread, 1 runs every system on the calling thread without starting any.
    explicit Scheduler(std::size_t worker_threads = 1);
    ~Scheduler();

    Scheduler(const Scheduler&) = delete;
    Scheduler& operator=(const Scheduler&) = delete;
    Scheduler(Scheduler&&) = delete;
    Scheduler& operator=(Scheduler&&) = delete;

    /// Adds a system to the end of a stage. It runs alone, never in parallel with others.
    /// @param stage Stage in which the system runs.
    /// @param name Name of the system, used in logs and profiling.
    /// @param system The system to run.
    void add_system(Stage stage, std::string_view name, System system);

    /// Adds a system to the end of a stage. It may run in parallel with neighbouring
    /// systems whose access does not conflict with its own.
    /// @param stage Stage in which the system runs.
    /// @param name Name of the system, used in logs and profiling.
    /// @param system The system to run.
    /// @param access Types that the system reads and writes.
    void add_system(Stage stage, std::string_view name, System system, Access access);

    /// Runs all systems of a stage, then applies the deferred commands.
    ///
    /// An exception thrown by a system is logged with the name of the system and thrown
    /// further. The systems after it do not run and the commands are not applied; systems
    /// of the same batch may still finish.
    /// @param stage Stage to run.
    /// @param world World passed to the systems.
    void run_stage(Stage stage, ecs::World& world);

    /// Returns the number of systems in a stage.
    /// @param stage Stage whose systems are counted.
    /// @return Number of systems added to the stage.
    std::size_t system_count(Stage stage) const;

private:
    struct NamedSystem
    {
        std::string name{};
        System system{};
        // Empty for a system that runs alone.
        std::optional<Access> access{};
    };

    // Positions of systems in a stage that run together.
    using Batch = std::vector<std::size_t>;

    // Shutdown is the last stage, so its value plus one is the number of stages.
    static constexpr std::size_t stage_count = static_cast<std::size_t>(Stage::Shutdown) + 1;

    // Groups the systems of a stage into batches, keeping their order.
    void update_batches(std::size_t stage);

    // Systems of every stage in the order they were added, indexed by the value of the stage.
    std::array<std::vector<NamedSystem>, stage_count> m_systems{};
    // Batches of every stage, updated when a system is added so running needs no allocation.
    std::array<std::vector<Batch>, stage_count> m_batches{};
    // Runs batches of several systems; empty with one worker thread.
    std::optional<ThreadPool> m_threads{};
};

template <typename... Ts>
Access& Access::reads()
{
    (m_reads.emplace_back(typeid(Ts)), ...);
    return *this;
}

template <typename... Ts>
Access& Access::writes()
{
    (m_writes.emplace_back(typeid(Ts)), ...);
    return *this;
}

} // namespace ember::core
