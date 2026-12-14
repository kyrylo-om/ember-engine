// Helpers built on C++26 static reflection. Everything here is resolved at compile time: a
// call is expanded into code for the concrete type, so there is no run-time type information.
//
// `template for` needs a range that is a constant expression with static storage, which is
// why the lists of members and enumerators go through std::define_static_array.
export module ember.common:reflect;

import std;

export namespace ember
{

/// Returns the name of a type without its namespaces.
/// @tparam T Type whose name is returned. References, const and aliases are ignored.
/// @return Name of the type, for example "Transform" for ember::Transform. For a
/// specialization of a class template it is the name of the template, for example "Handle"
/// for ember::Handle<ember::Texture>.
template <typename T>
consteval std::string_view type_name()
{
    constexpr std::meta::info type = std::meta::dealias(^^std::remove_cvref_t<T>);
    if constexpr (std::meta::has_identifier(type))
    {
        return std::meta::identifier_of(type);
    }
    else if constexpr (std::meta::has_template_arguments(type))
    {
        return std::meta::identifier_of(std::meta::template_of(type));
    }
    else
    {
        // Types without a name of their own, such as int or pointers
        return std::define_static_string(std::meta::display_string_of(type));
    }
}

/// Calls a function for each non-static data member of an aggregate, in declaration order.
/// @tparam T Aggregate type. If it is const, the members are passed as const references.
/// @param object Object whose members are visited.
/// @param visitor Called as visitor(name, member) with the name of the member as
/// std::string_view and a reference to the member.
template <typename T, typename F>
    requires std::is_aggregate_v<std::remove_const_t<T>>
constexpr void for_each_field(T& object, F&& visitor)
{
    // Members of an aggregate are public, so the access of this function sees all of them
    template for (constexpr std::meta::info member :
                  std::define_static_array(std::meta::nonstatic_data_members_of(
                      ^^std::remove_const_t<T>, std::meta::access_context::current())))
    {
        visitor(std::meta::identifier_of(member), object.[:member:]);
    }
}

/// Returns the name of an enumerator.
/// @tparam E Enumeration type.
/// @param value Value to look up.
/// @return Name of the enumerator, for example "FixedUpdate" for Stage::FixedUpdate, or
/// nothing if no enumerator has this value.
template <typename E>
    requires std::is_enum_v<E>
[[nodiscard]] constexpr std::optional<std::string_view> enum_to_string(E value)
{
    template for (constexpr std::meta::info enumerator :
                  std::define_static_array(std::meta::enumerators_of(^^E)))
    {
        if (value == [:enumerator:])
        {
            return std::meta::identifier_of(enumerator);
        }
    }
    return std::nullopt;
}

/// Returns the enumerator with the given name.
/// @tparam E Enumeration type.
/// @param name Name of the enumerator without the type, for example "FixedUpdate".
/// @return The enumerator, or nothing if E has no enumerator with this name.
template <typename E>
    requires std::is_enum_v<E>
[[nodiscard]] constexpr std::optional<E> enum_from_string(std::string_view name)
{
    template for (constexpr std::meta::info enumerator :
                  std::define_static_array(std::meta::enumerators_of(^^E)))
    {
        if (name == std::meta::identifier_of(enumerator))
        {
            return [:enumerator:];
        }
    }
    return std::nullopt;
}

} // namespace ember
