#include <catch_amalgamated.hpp>

import ember.core;
import ember.ecs;
import std;

using ember::core::Access;
using ember::core::Application;
using ember::core::EventBus;
using ember::core::FixedTimestep;
using ember::core::Scheduler;
using ember::core::Seconds;
using ember::core::Stage;
using ember::ecs::World;

namespace
{

constexpr Seconds frame{1.0f / 60.0f};

struct Collision
{
    std::uint32_t first = 0;
    std::uint32_t second = 0;
    float depth = 0.0f;
};

} // namespace

TEST_CASE("publishing and reading events")
{
    constexpr std::uint32_t event_count = 10'000;

    EventBus bus;
    BENCHMARK("publish 10000 events, advance the frame, read them")
    {
        for (std::uint32_t index = 0; index < event_count; ++index)
        {
            bus.publish(Collision{index, index + 1, 0.5f});
        }
        bus.advance_frame();

        float total_depth = 0.0f;
        for (const Collision& collision : bus.read<Collision>())
        {
            total_depth += collision.depth;
        }
        return total_depth;
    };

    // One event at a time, which is how most systems publish: the cost of one call.
    BENCHMARK("publish one event and advance the frame")
    {
        bus.publish(Collision{1, 2, 0.5f});
        bus.advance_frame();
        return bus.read<Collision>().size();
    };
}

TEST_CASE("running systems")
{
    // Systems that do almost nothing, so the time is the cost of the scheduler itself.
    for (const int system_count : {1, 10, 100})
    {
        Scheduler scheduler;
        World world;
        std::uint64_t calls = 0;
        for (int index = 0; index < system_count; ++index)
        {
            scheduler.add_system(Stage::Update, "count", [&calls](World&) { ++calls; });
        }

        BENCHMARK(std::format("a stage with {} systems", system_count))
        {
            scheduler.run_stage(Stage::Update, world);
            return calls;
        };
    }
}

TEST_CASE("running systems in parallel")
{
    // Systems that each sum their own array, like systems that update different components.
    constexpr int system_count = 8;
    for (const std::size_t values_per_system : {std::size_t{1'000}, std::size_t{100'000}})
    {
        for (const std::size_t worker_threads : {std::size_t{1}, std::size_t{0}})
        {
            Scheduler scheduler{worker_threads};
            World world;
            std::vector<std::vector<float>> arrays(system_count,
                                                   std::vector<float>(values_per_system, 1.0f));
            std::vector<float> sums(system_count);
            for (int index = 0; index < system_count; ++index)
            {
                const auto position = static_cast<std::size_t>(index);
                scheduler.add_system(
                    Stage::Update, "sum",
                    [&arrays, &sums, position](World&)
                    {
                        sums[position] =
                            std::ranges::fold_left(arrays[position], 0.0f, std::plus{});
                    },
                    Access{});
            }

            BENCHMARK(std::format("{} systems, {} values each, {}", system_count, values_per_system,
                                  worker_threads == 1 ? "one thread" : "all threads"))
            {
                scheduler.run_stage(Stage::Update, world);
                return sums.front();
            };
        }
    }
}

TEST_CASE("a frame of an application without systems")
{
    Application app;
    BENCHMARK("update")
    {
        app.update(frame);
        return app.is_running();
    };
}

TEST_CASE("splitting frame time into fixed steps")
{
    FixedTimestep timestep{frame, 5};
    BENCHMARK("advance")
    {
        return timestep.advance(frame);
    };
}

TEST_CASE("logging a message that the level filters out")
{
    // A debug message is below the default level. It must cost almost nothing, because such
    // calls stay in the code of a finished game.
    const int value = 42;
    BENCHMARK("log_debug below the level")
    {
        ember::core::log_debug("value {} of {}", value, "something");
        return value;
    };
}
