module ember.common;

import std;

namespace ember
{

namespace
{

// Deeper documents are rejected, so a malicious file cannot overflow the stack of the parser.
constexpr int max_depth = 256;

// Code points outside the Basic Multilingual Plane are written in \u escapes as two halves.
constexpr std::uint32_t high_surrogate_first = 0xD800;
constexpr std::uint32_t low_surrogate_first = 0xDC00;
constexpr std::uint32_t low_surrogate_last = 0xDFFF;
constexpr std::uint32_t surrogate_bits = 10;
constexpr std::uint32_t supplementary_first = 0x10000;

// Characters below the space must be escaped in JSON strings.
constexpr char first_printable = ' ';

class Parser
{
public:
    explicit Parser(std::string_view text) : m_text{text}
    {
    }

    std::expected<Json, JsonError> parse_document()
    {
        std::expected<Json, JsonError> value = parse_value(0);
        if (value)
        {
            skip_whitespace();
            if (m_position != m_text.size())
            {
                return fail("unexpected text after the value");
            }
        }
        return value;
    }

private:
    std::string_view m_text{};
    std::size_t m_position = 0;

    std::unexpected<JsonError> fail(std::string_view message) const
    {
        std::size_t line = 1;
        std::size_t column = 1;
        for (const char character : m_text.substr(0, m_position))
        {
            column = character == '\n' ? 1 : column + 1;
            line += character == '\n' ? 1 : 0;
        }
        return std::unexpected{
            JsonError{.message = std::format("line {}, column {}: {}", line, column, message)}};
    }

    bool is_at_end() const
    {
        return m_position >= m_text.size();
    }

    char peek() const
    {
        return is_at_end() ? '\0' : m_text[m_position];
    }

    void skip_whitespace()
    {
        while (!is_at_end() &&
               (peek() == ' ' || peek() == '\t' || peek() == '\n' || peek() == '\r'))
        {
            ++m_position;
        }
    }

    bool consume(std::string_view word)
    {
        if (m_text.substr(m_position).starts_with(word))
        {
            m_position += word.size();
            return true;
        }
        return false;
    }

    std::expected<Json, JsonError> parse_value(int depth)
    {
        if (depth > max_depth)
        {
            return fail("the document is nested too deeply");
        }
        skip_whitespace();
        switch (peek())
        {
            case '{':
                return parse_object(depth);
            case '[':
                return parse_array(depth);
            case '"':
            {
                std::expected<std::string, JsonError> text = parse_string();
                if (!text)
                {
                    return std::unexpected{std::move(text.error())};
                }
                return Json{std::move(*text)};
            }
            case 't':
            case 'f':
            case 'n':
                if (consume("true"))
                {
                    return Json{true};
                }
                if (consume("false"))
                {
                    return Json{false};
                }
                if (consume("null"))
                {
                    return Json{};
                }
                return fail("expected a value");
            default:
                return parse_number();
        }
    }

    std::expected<Json, JsonError> parse_object(int depth)
    {
        ++m_position;
        Json::Object members{};
        skip_whitespace();
        if (consume("}"))
        {
            return Json{std::move(members)};
        }
        while (true)
        {
            skip_whitespace();
            if (peek() != '"')
            {
                return fail("expected the name of a member in quotes");
            }
            std::expected<std::string, JsonError> name = parse_string();
            if (!name)
            {
                return std::unexpected{std::move(name.error())};
            }
            skip_whitespace();
            if (!consume(":"))
            {
                return fail("expected ':'");
            }
            std::expected<Json, JsonError> value = parse_value(depth + 1);
            if (!value)
            {
                return value;
            }
            members.emplace_back(std::move(*name), std::move(*value));
            skip_whitespace();
            if (consume("}"))
            {
                return Json{std::move(members)};
            }
            if (!consume(","))
            {
                return fail("expected ',' or '}'");
            }
        }
    }

    std::expected<Json, JsonError> parse_array(int depth)
    {
        ++m_position;
        Json::Array elements{};
        skip_whitespace();
        if (consume("]"))
        {
            return Json{std::move(elements)};
        }
        while (true)
        {
            std::expected<Json, JsonError> value = parse_value(depth + 1);
            if (!value)
            {
                return value;
            }
            elements.push_back(std::move(*value));
            skip_whitespace();
            if (consume("]"))
            {
                return Json{std::move(elements)};
            }
            if (!consume(","))
            {
                return fail("expected ',' or ']'");
            }
        }
    }

    std::expected<Json, JsonError> parse_number()
    {
        // The JSON grammar: -? (0 | [1-9][0-9]*) (. [0-9]+)? ([eE] [+-]? [0-9]+)?
        const std::size_t start = m_position;
        const auto is_digit = [this]
        {
            return peek() >= '0' && peek() <= '9';
        };
        const auto skip_digits = [&]
        {
            const std::size_t first = m_position;
            while (is_digit())
            {
                ++m_position;
            }
            return m_position > first;
        };

        consume("-");
        if (!consume("0") && !skip_digits())
        {
            m_position = start;
            return fail("expected a value");
        }
        if (consume(".") && !skip_digits())
        {
            return fail("expected digits after '.'");
        }
        if (consume("e") || consume("E"))
        {
            if (!consume("+"))
            {
                consume("-");
            }
            if (!skip_digits())
            {
                return fail("expected digits in the exponent");
            }
        }

        double number = 0.0;
        const std::string_view text = m_text.substr(start, m_position - start);
        const std::from_chars_result result =
            std::from_chars(text.data(), text.data() + text.size(), number);
        if (result.ec != std::errc{})
        {
            m_position = start;
            return fail("the number is out of range");
        }
        return Json{number};
    }

    std::expected<std::uint32_t, JsonError> parse_hex4()
    {
        constexpr std::size_t hex_digits = 4;
        constexpr int hex_base = 16;
        if (m_text.size() - m_position < hex_digits)
        {
            return fail("expected four hexadecimal digits");
        }
        std::uint32_t code = 0;
        const char* first = m_text.data() + m_position;
        const std::from_chars_result result =
            std::from_chars(first, first + hex_digits, code, hex_base);
        if (result.ptr != first + hex_digits)
        {
            return fail("expected four hexadecimal digits");
        }
        m_position += hex_digits;
        return code;
    }

    static void append_utf8(std::string& text, std::uint32_t code)
    {
        constexpr std::uint32_t one_byte_last = 0x7F;
        constexpr std::uint32_t two_bytes_last = 0x7FF;
        constexpr std::uint32_t three_bytes_last = 0xFFFF;
        constexpr std::uint32_t continuation = 0x80;
        constexpr std::uint32_t continuation_bits = 6;
        constexpr std::uint32_t continuation_mask = 0x3F;
        constexpr std::uint32_t two_bytes_lead = 0xC0;
        constexpr std::uint32_t three_bytes_lead = 0xE0;
        constexpr std::uint32_t four_bytes_lead = 0xF0;

        const auto put = [&](std::uint32_t byte)
        {
            text += static_cast<char>(byte);
        };
        const auto tail = [&](std::uint32_t shift)
        {
            put(continuation | ((code >> shift) & continuation_mask));
        };

        if (code <= one_byte_last)
        {
            put(code);
        }
        else if (code <= two_bytes_last)
        {
            put(two_bytes_lead | (code >> continuation_bits));
            tail(0);
        }
        else if (code <= three_bytes_last)
        {
            put(three_bytes_lead | (code >> (2 * continuation_bits)));
            tail(continuation_bits);
            tail(0);
        }
        else
        {
            put(four_bytes_lead | (code >> (3 * continuation_bits)));
            tail(2 * continuation_bits);
            tail(continuation_bits);
            tail(0);
        }
    }

    std::expected<std::string, JsonError> parse_string()
    {
        ++m_position;
        std::string text{};
        while (true)
        {
            if (is_at_end())
            {
                return fail("the string has no closing quote");
            }
            const char character = m_text[m_position];
            if (character == '"')
            {
                ++m_position;
                return text;
            }
            if (static_cast<unsigned char>(character) < first_printable)
            {
                return fail("control characters must be escaped in strings");
            }
            ++m_position;
            if (character != '\\')
            {
                text += character;
                continue;
            }
            const char escape = peek();
            ++m_position;
            switch (escape)
            {
                case '"':
                case '\\':
                case '/':
                    text += escape;
                    break;
                case 'b':
                    text += '\b';
                    break;
                case 'f':
                    text += '\f';
                    break;
                case 'n':
                    text += '\n';
                    break;
                case 'r':
                    text += '\r';
                    break;
                case 't':
                    text += '\t';
                    break;
                case 'u':
                {
                    std::expected<std::uint32_t, JsonError> code = parse_hex4();
                    if (!code)
                    {
                        return std::unexpected{std::move(code.error())};
                    }
                    if (*code >= high_surrogate_first && *code < low_surrogate_first)
                    {
                        if (!consume("\\u"))
                        {
                            return fail("expected the second half of a surrogate pair");
                        }
                        std::expected<std::uint32_t, JsonError> low = parse_hex4();
                        if (!low)
                        {
                            return std::unexpected{std::move(low.error())};
                        }
                        if (*low < low_surrogate_first || *low > low_surrogate_last)
                        {
                            return fail("expected the second half of a surrogate pair");
                        }
                        *code = supplementary_first +
                                ((*code - high_surrogate_first) << surrogate_bits) +
                                (*low - low_surrogate_first);
                    }
                    else if (*code >= low_surrogate_first && *code <= low_surrogate_last)
                    {
                        return fail("a surrogate pair must start with its first half");
                    }
                    append_utf8(text, *code);
                    break;
                }
                default:
                    --m_position;
                    return fail("unknown escape sequence");
            }
        }
    }
};

void write_string(std::string& out, std::string_view text)
{
    out += '"';
    for (const char character : text)
    {
        switch (character)
        {
            case '"':
                out += "\\\"";
                break;
            case '\\':
                out += "\\\\";
                break;
            case '\n':
                out += "\\n";
                break;
            case '\r':
                out += "\\r";
                break;
            case '\t':
                out += "\\t";
                break;
            default:
                if (static_cast<unsigned char>(character) < first_printable)
                {
                    std::format_to(std::back_inserter(out), "\\u{:04x}",
                                   static_cast<unsigned char>(character));
                }
                else
                {
                    out += character;
                }
        }
    }
    out += '"';
}

void write_number(std::string& out, double number)
{
    if (!std::isfinite(number))
    {
        out += "null";
        return;
    }
    // std::format writes the shortest text that reads back as the same double, and whole
    // numbers without a fraction, so 3.0 is written as 3
    std::format_to(std::back_inserter(out), "{}", number);
}

bool is_container(const Json& json)
{
    return json.as_array() != nullptr || json.as_object() != nullptr;
}

void write_value(std::string& out, const Json& json, int indent, int level);

void write_line_break(std::string& out, int indent, int level)
{
    out += '\n';
    out.append(static_cast<std::size_t>(indent * level), ' ');
}

const Json& value_of(const Json& element)
{
    return element;
}

const Json& value_of(const std::pair<std::string, Json>& member)
{
    return member.second;
}

// Writes the elements of an array or the members of an object. A container whose elements are
// all scalars stays on one line, so small values such as {"x": 1, "y": 2} are easy to read.
template <typename Elements, typename WriteElement>
void write_container(std::string& out, const Elements& elements, char open, char close, int indent,
                     int level, WriteElement write_element)
{
    out += open;
    if (elements.empty())
    {
        out += close;
        return;
    }
    const bool is_flat =
        indent == 0 || std::ranges::none_of(elements, [](const auto& element)
                                            { return is_container(value_of(element)); });
    bool is_first = true;
    for (const auto& element : elements)
    {
        if (!is_first)
        {
            out += ',';
        }
        if (is_flat)
        {
            out += is_first ? "" : " ";
        }
        else
        {
            write_line_break(out, indent, level + 1);
        }
        is_first = false;
        write_element(element, is_flat ? level : level + 1);
    }
    if (!is_flat)
    {
        write_line_break(out, indent, level);
    }
    out += close;
}

void write_value(std::string& out, const Json& json, int indent, int level)
{
    if (json.is_null())
    {
        out += "null";
    }
    else if (const std::optional<bool> boolean = json.as_bool())
    {
        out += *boolean ? "true" : "false";
    }
    else if (const std::optional<double> number = json.as_number())
    {
        write_number(out, *number);
    }
    else if (const std::string* text = json.as_string())
    {
        write_string(out, *text);
    }
    else if (const Json::Array* elements = json.as_array())
    {
        write_container(out, *elements, '[', ']', indent, level,
                        [&](const Json& element, int element_level)
                        { write_value(out, element, indent, element_level); });
    }
    else if (const Json::Object* members = json.as_object())
    {
        write_container(out, *members, '{', '}', indent, level,
                        [&](const auto& member, int member_level)
                        {
                            write_string(out, member.first);
                            out += ": ";
                            write_value(out, member.second, indent, member_level);
                        });
    }
}

} // namespace

Json::Json(std::nullptr_t) : m_value{nullptr}
{
}

Json::Json(bool value) : m_value{value}
{
}

Json::Json(double value) : m_value{value}
{
}

Json::Json(std::string value) : m_value{std::move(value)}
{
}

Json::Json(std::string_view value) : m_value{std::string{value}}
{
}

Json::Json(const char* value) : m_value{std::string{value}}
{
}

Json::Json(Array value) : m_value{std::move(value)}
{
}

Json::Json(Object value) : m_value{std::move(value)}
{
}

std::expected<Json, JsonError> Json::parse(std::string_view text)
{
    return Parser{text}.parse_document();
}

std::string Json::dump(int indent) const
{
    std::string out{};
    write_value(out, *this, std::max(indent, 0), 0);
    return out;
}

bool Json::is_null() const
{
    return std::holds_alternative<std::nullptr_t>(m_value);
}

std::optional<bool> Json::as_bool() const
{
    if (const bool* value = std::get_if<bool>(&m_value))
    {
        return *value;
    }
    return std::nullopt;
}

std::optional<double> Json::as_number() const
{
    if (const double* value = std::get_if<double>(&m_value))
    {
        return *value;
    }
    return std::nullopt;
}

const std::string* Json::as_string() const
{
    return std::get_if<std::string>(&m_value);
}

const Json::Array* Json::as_array() const
{
    return std::get_if<Array>(&m_value);
}

const Json::Object* Json::as_object() const
{
    return std::get_if<Object>(&m_value);
}

const Json* Json::find(std::string_view name) const
{
    const Object* members = as_object();
    if (members == nullptr)
    {
        return nullptr;
    }
    const auto member = std::ranges::find(*members, name, &Object::value_type::first);
    return member == members->end() ? nullptr : &member->second;
}

} // namespace ember
