module;

// The standard library cannot wait for input with a timeout, and a reader blocked in std::getline
// could never be stopped. These headers have no module.
#include <poll.h>
#include <unistd.h>

module ember.debug;

import ember.core;
import ember.ecs;
import std;

namespace ember::debug
{

namespace
{

constexpr int poll_timeout_milliseconds = 100;
constexpr std::size_t read_buffer_size = 256;

struct Command
{
    std::string description{};
    CommandHandler handler{};
};

} // namespace

struct Console::State
{
    std::map<std::string, Command, std::less<>> commands{};
    std::mutex queue_mutex{};
    std::vector<std::string> queue{};
    // Last member, so the reader stops before the queue it writes to is destroyed.
    std::jthread terminal{};

    void push(std::string line)
    {
        const std::scoped_lock lock{queue_mutex};
        queue.push_back(std::move(line));
    }

    void read_terminal(const std::stop_token& stop)
    {
        std::array<char, read_buffer_size> buffer{};
        std::string line{};
        pollfd input{.fd = STDIN_FILENO, .events = POLLIN, .revents = 0};

        while (!stop.stop_requested())
        {
            if (poll(&input, 1, poll_timeout_milliseconds) <= 0)
            {
                continue;
            }
            const ssize_t count = read(STDIN_FILENO, buffer.data(), buffer.size());
            // End of input: the terminal is gone or stdin was redirected from a finished file.
            if (count <= 0)
            {
                return;
            }
            for (const char character : std::span{buffer}.first(static_cast<std::size_t>(count)))
            {
                if (character == '\n')
                {
                    push(std::exchange(line, {}));
                }
                else
                {
                    line += character;
                }
            }
        }
    }
};

std::vector<std::string_view> split_command_line(std::string_view line)
{
    std::vector<std::string_view> words{};
    for (const auto word : line | std::views::split(' '))
    {
        if (!word.empty())
        {
            words.emplace_back(word);
        }
    }
    return words;
}

Console::Console() : m_state{std::make_unique<State>()}
{
}

Console::~Console() = default;
Console::Console(Console&& other) noexcept = default;
Console& Console::operator=(Console&& other) noexcept = default;

void Console::add_command(std::string_view name, std::string_view description,
                          CommandHandler handler)
{
    m_state->commands.insert_or_assign(std::string{name},
                                       Command{std::string{description}, std::move(handler)});
}

std::vector<CommandInfo> Console::commands() const
{
    std::vector<CommandInfo> infos{};
    infos.reserve(m_state->commands.size());
    for (const auto& [name, command] : m_state->commands)
    {
        infos.push_back({name, command.description});
    }
    return infos;
}

CommandResult Console::execute(ecs::World& world, std::string_view line)
{
    const std::vector<std::string_view> words = split_command_line(line);
    if (words.empty())
    {
        return std::string{};
    }
    const auto found = m_state->commands.find(words.front());
    if (found == m_state->commands.end())
    {
        return std::unexpected{std::format("unknown command '{}'", words.front())};
    }
    return found->second.handler(world, std::span{words}.subspan(1));
}

void Console::submit(std::string line)
{
    m_state->push(std::move(line));
}

void Console::run_pending(ecs::World& world)
{
    std::vector<std::string> lines{};
    {
        const std::scoped_lock lock{m_state->queue_mutex};
        lines.swap(m_state->queue);
    }
    for (const std::string& line : lines)
    {
        const CommandResult result = execute(world, line);
        if (!result)
        {
            core::log_warning("{}", result.error());
        }
        else if (!result->empty())
        {
            core::log_info("{}", *result);
        }
    }
}

void Console::start_terminal()
{
    if (m_state->terminal.joinable())
    {
        return;
    }
    try
    {
        m_state->terminal = std::jthread{[state = m_state.get()](const std::stop_token& stop)
                                         { state->read_terminal(stop); }};
    }
    catch (const std::system_error& error)
    {
        core::log_error("debug: the terminal cannot be read: {}", error.what());
    }
}

void Console::stop_terminal()
{
    // Assigning an empty thread asks the running one to stop and waits for it.
    m_state->terminal = std::jthread{};
}

} // namespace ember::debug
