module ember.platform;

import :native;
import raylib;
import std;

namespace ember::platform
{

struct Audio::Resources
{
    // Declared first, so the device closes after all sounds and music are freed.
    raylib::AudioDevice device{};
    ResourceTable<Sound, raylib::Sound> sounds{};
    ResourceTable<Music, raylib::Music> music{};
};

Audio::Audio() : m_resources{std::make_unique<Resources>()}
{
}

Audio::~Audio() = default;
Audio::Audio(Audio&& other) noexcept = default;
Audio& Audio::operator=(Audio&& other) noexcept = default;

std::expected<Audio, PlatformError> Audio::open()
{
    if (raylib::AudioDevice::IsReady())
    {
        return std::unexpected{PlatformError::AudioUnavailable};
    }
    try
    {
        return Audio{};
    }
    catch (const raylib::RaylibException&)
    {
        return std::unexpected{PlatformError::AudioUnavailable};
    }
}

std::expected<Handle<Sound>, PlatformError> Audio::load_sound(std::span<const std::byte> data,
                                                              std::string_view format)
{
    try
    {
        const raylib::Wave wave{std::string{format}, to_native_bytes(data),
                                static_cast<int>(data.size())};
        return m_resources->sounds.add(raylib::Sound{wave});
    }
    catch (const raylib::RaylibException&)
    {
        return std::unexpected{PlatformError::InvalidData};
    }
}

void Audio::unload_sound(Handle<Sound> sound)
{
    stop_sound(sound);
    m_resources->sounds.remove(sound);
}

void Audio::play_sound(Handle<Sound> sound, float volume)
{
    if (raylib::Sound* found = m_resources->sounds.find(sound))
    {
        found->SetVolume(volume);
        found->Play();
    }
}

void Audio::stop_sound(Handle<Sound> sound)
{
    if (raylib::Sound* found = m_resources->sounds.find(sound))
    {
        found->Stop();
    }
}

std::expected<Handle<Music>, PlatformError> Audio::load_music(std::span<const std::byte> data,
                                                              std::string_view format)
{
    try
    {
        // Raylib's signature is not const, but it only reads the data while decoding.
        auto* bytes = const_cast<unsigned char*>(to_native_bytes(data));
        return m_resources->music.add(
            raylib::Music{std::string{format}, bytes, static_cast<int>(data.size())});
    }
    catch (const raylib::RaylibException&)
    {
        return std::unexpected{PlatformError::InvalidData};
    }
}

void Audio::unload_music(Handle<Music> music)
{
    stop_music(music);
    m_resources->music.remove(music);
}

void Audio::play_music(Handle<Music> music, bool is_looping)
{
    if (raylib::Music* found = m_resources->music.find(music))
    {
        found->SetLooping(is_looping);
        found->Play();
    }
}

void Audio::pause_music(Handle<Music> music)
{
    if (raylib::Music* found = m_resources->music.find(music))
    {
        found->Pause();
    }
}

void Audio::resume_music(Handle<Music> music)
{
    if (raylib::Music* found = m_resources->music.find(music))
    {
        found->Resume();
    }
}

void Audio::stop_music(Handle<Music> music)
{
    if (raylib::Music* found = m_resources->music.find(music))
    {
        found->Stop();
    }
}

void Audio::set_music_volume(Handle<Music> music, float volume)
{
    if (raylib::Music* found = m_resources->music.find(music))
    {
        found->SetVolume(volume);
    }
}

bool Audio::is_music_playing(Handle<Music> music) const
{
    const raylib::Music* found = m_resources->music.find(music);
    return found != nullptr && found->IsPlaying();
}

void Audio::set_master_volume(float volume)
{
    m_resources->device.SetVolume(volume);
}

void Audio::update()
{
    m_resources->music.for_each([](raylib::Music& music) { music.Update(); });
}

} // namespace ember::platform
