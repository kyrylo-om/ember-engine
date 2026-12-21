module ember.debug;

import ember.core;
import ember.ecs;
import ember.platform;
import std;

namespace ember::debug
{

namespace
{

CommandResult run_help(ecs::World& world, std::span<const std::string_view>)
{
    std::string text{};
    for (const CommandInfo& command : world.resource<Console>().commands())
    {
        text += std::format("{}: {}\n", command.name, command.description);
    }
    return text;
}

CommandResult run_quit(ecs::World& world, std::span<const std::string_view>)
{
    world.resource<core::EventBus>().publish(core::ExitRequested{});
    return std::string{};
}

CommandResult run_entities(ecs::World& world, std::span<const std::string_view>)
{
    std::string text{};
    for (const ecs::Entity entity : named_entities(world))
    {
        text += std::format("{}\n", world.get<ecs::Name>(entity).value);
    }
    return text;
}

CommandResult run_inspect(ecs::World& world, std::span<const std::string_view> arguments)
{
    if (arguments.size() != 1)
    {
        return std::unexpected{std::string{"usage: inspect <name>"}};
    }
    const std::vector<ecs::Entity> found = find_entities(world, arguments.front());
    if (found.empty())
    {
        return std::unexpected{std::format("no entity named '{}'", arguments.front())};
    }
    world.resource<DebugOverlay>().select(found.front());

    std::string text{arguments.front()};
    for (const ComponentSummary& component : inspect(world, found.front())->components)
    {
        text += std::format("\n  {}", component.name);
        for (const ecs::ComponentField& field : component.fields)
        {
            text += std::format("\n    {}: {}", field.name, field.value);
        }
    }
    return text;
}

CommandResult run_log_level(ecs::World&, std::span<const std::string_view> arguments)
{
    static constexpr std::array levels{
        std::pair{std::string_view{"trace"}, core::LogLevel::Trace},
        std::pair{std::string_view{"debug"}, core::LogLevel::Debug},
        std::pair{std::string_view{"info"}, core::LogLevel::Info},
        std::pair{std::string_view{"warning"}, core::LogLevel::Warning},
        std::pair{std::string_view{"error"}, core::LogLevel::Error},
    };
    if (arguments.size() == 1)
    {
        for (const auto& [name, level] : levels)
        {
            if (name == arguments.front())
            {
                core::set_log_level(level);
                return std::string{};
            }
        }
    }
    return std::unexpected{std::string{"usage: log_level <trace|debug|info|warning|error>"}};
}

CommandResult run_ui_scale(ecs::World& world, std::span<const std::string_view> arguments)
{
    auto& overlay = world.resource<DebugOverlay>();
    if (arguments.empty())
    {
        return std::format("{}", overlay.ui_scale());
    }
    float scale = 0.0f;
    const std::string_view text = arguments.front();
    const auto [end, error] = std::from_chars(text.data(), text.data() + text.size(), scale);
    if (arguments.size() != 1 || error != std::errc{} || end != text.data() + text.size() ||
        !(scale > 0.0f))
    {
        return std::unexpected{std::string{"usage: ui_scale [factor greater than zero]"}};
    }
    overlay.set_ui_scale(scale);
    return std::string{};
}

std::vector<EntitySummary> summarize_named_entities(const ecs::World& world)
{
    std::vector<EntitySummary> summaries{};
    for (const ecs::Entity entity : named_entities(world))
    {
        if (std::optional<EntitySummary> summary = inspect(world, entity))
        {
            summaries.push_back(std::move(*summary));
        }
    }
    return summaries;
}

// Applies the changes made in the inspector. Dragging a value makes a change every frame, so a
// reason why it is refused is logged only when it differs from the last one.
void apply_edits(ecs::World& world, std::string& last_problem)
{
    for (const FieldEdit& edit : world.resource<DebugOverlay>().take_edits())
    {
        const std::expected<void, std::string> result = apply_edit(world, edit);
        const std::string problem = result ? std::string{} : result.error();
        if (!problem.empty() && problem != last_problem)
        {
            core::log_warning("{}", problem);
        }
        last_problem = problem;
    }
}

} // namespace

void DebugPlugin::build(core::Application& app) const
{
    ecs::World& world = app.world();

    Console console{};
    console.add_command("help", "lists the commands", run_help);
    console.add_command("quit", "asks the application to exit", run_quit);
    console.add_command("entities", "lists the entities with a name", run_entities);
    console.add_command("inspect",
                        "inspect <name>: selects an entity and lists its components and fields",
                        run_inspect);
    console.add_command("log_level", "log_level <level>: sets the lowest level of written logs",
                        run_log_level);
    console.add_command("ui_scale", "ui_scale [factor]: shows or sets the scale of the overlay",
                        run_ui_scale);
    if (settings.is_terminal_enabled)
    {
        console.start_terminal();
    }
    world.insert_resource(std::move(console));

    DebugOverlay overlay{settings.max_log_lines};
    overlay.set_visible(settings.is_visible);
    overlay.set_ui_scale(settings.ui_scale);
    overlay.set_colliders_outlined(settings.are_colliders_outlined);
    world.insert_resource(std::move(overlay));

    app.add_system(core::Stage::PreUpdate, "debug.update",
                   [toggle_key = settings.toggle_key](ecs::World& systems_world)
                   {
                       auto& debug_overlay = systems_world.resource<DebugOverlay>();
                       const auto& input = systems_world.resource<platform::Input>();
                       if (input.is_key_pressed(toggle_key) && !debug_overlay.is_console_focused())
                       {
                           debug_overlay.set_visible(!debug_overlay.is_visible());
                       }
                       systems_world.resource<Console>().run_pending(systems_world);
                   });
    app.add_system(core::Stage::Render, "debug.draw_overlay",
                   [last_problem = std::string{}](ecs::World& systems_world) mutable
                   {
                       auto& debug_overlay = systems_world.resource<DebugOverlay>();
                       std::vector<EntitySummary> entities{};
                       if (debug_overlay.is_visible())
                       {
                           if (debug_overlay.are_colliders_outlined())
                           {
                               draw_collider_outlines(systems_world,
                                                      systems_world.resource<platform::Graphics>());
                           }
                           entities = summarize_named_entities(systems_world);
                       }
                       const core::Seconds frame_time = systems_world.resource<core::Time>().delta;
                       if (std::optional<std::string> line =
                               debug_overlay.draw(frame_time, entities))
                       {
                           systems_world.resource<Console>().submit(std::move(*line));
                       }
                       apply_edits(systems_world, last_problem);
                   });
}

} // namespace ember::debug
