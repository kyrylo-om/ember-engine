module ember.platform;

import ember.common;
import ember.core;
import ember.ecs;
import std;

namespace ember::platform
{

void PlatformPlugin::build(core::Application& app) const
{
    ecs::World& world = app.world();

    std::expected<Window, PlatformError> window = Window::open(settings.window);
    if (!window)
    {
        core::log_error("platform: the window cannot be opened");
        app.request_exit();
        return;
    }
    // The order matters: resources are destroyed in reverse, and textures, fonts and sounds
    // have to be freed while the window and the audio device are still open.
    world.insert_resource(std::move(*window));
    world.insert_resource(Graphics{});
    world.insert_resource(Input{});

    if (settings.is_audio_enabled)
    {
        if (std::expected<Audio, PlatformError> audio = Audio::open())
        {
            world.insert_resource(std::move(*audio));
        }
        else
        {
            core::log_warning("platform: no audio device, the game runs without sound");
        }
    }

    app.add_system(core::Stage::PreUpdate, "platform.update",
                   [](ecs::World& systems_world)
                   {
                       poll_input(systems_world.resource<Input>());
                       if (Audio* audio = systems_world.try_resource<Audio>())
                       {
                           audio->update();
                       }
                       if (systems_world.resource<Window>().should_close())
                       {
                           systems_world.resource<core::EventBus>().publish(core::ExitRequested{});
                       }
                   });
    app.add_system(core::Stage::PreRender, "platform.begin_frame",
                   [clear_color = settings.clear_color](ecs::World& systems_world)
                   { systems_world.resource<Graphics>().begin_frame(clear_color); });
    app.add_system(core::Stage::PostRender, "platform.end_frame", [](ecs::World& systems_world)
                   { systems_world.resource<Graphics>().end_frame(); });
}

} // namespace ember::platform
