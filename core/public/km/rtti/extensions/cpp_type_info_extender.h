//!
//! @file   km/rtti/extensions/cpp_type_info_extender.h
//! @author KanjiMachine
//! @brief  Extender for native C++ types.
//!

#pragma once

// C++
#include <type_traits>
#include <tuple>

// km.common
#include <km/span.h>
#include <km/traits.h>

#include "type_info_extender.h"

namespace km::rtti::info
{
class type_info;
}

namespace km::rtti::extensions
{
class function_info_extender;
class variable_info_extender;
}

namespace km::rtti::extensions
{

//! @brief Extender for native C++ types.
template<typename T>
class cpp_type_info_extender final : protected type_info_extender
{
	static_assert(
		std::is_same_v<T, std::conditional_t<std::is_function_v<T>, T, std::decay_t<T>>>,
		"km::rtti::extensions::cpp_type_info_extender requires a decayed type (except for functions).");

public:
	//! @brief Create a native type info extender.
	//! @param t_token The token that the extender will use.
	explicit cpp_type_info_extender(token const& t_token);

	cpp_type_info_extender(cpp_type_info_extender const&) = default;
	cpp_type_info_extender(cpp_type_info_extender&&) noexcept;

	//! @brief Add enumerators to this enumeration type.
	//! @param t_enumerators Span holding information about the enumerators to add, in the form of a Value-Name tuple.
	//! @return true on success; false otherwise.
	template<typename U = T, typename = std::enable_if_t<std::is_enum_v<U>>>
	bool add_enumerators(span<std::tuple<T, std::string_view> const> t_enumerators);

	//! @brief Set the base classes of this class type.
	//! @tparam BaseClasses The base classes of this class type.
	//! @return true on success; false otherwise.
	template<typename ...BaseClasses, typename U = T, typename = std::enable_if_t<std::is_class_v<U>>>
	bool set_base_classes();

	//! @brief Add a new variable to this class type.
	//! This extender will own the changes introduced by the result extender.
	//! @tparam Variable Pointer to the member variable to add.
	//! @param t_name The name of the new variable.
	//! @return An extender for the new variable on success; an invalid extender otherwise.
	template<auto Variable, typename U = T, typename = std::enable_if_t<std::is_class_v<U>>>
	variable_info_extender add_variable(std::string_view t_name);

	//! @brief Add a new non-static member function to this type.
	//! This extender will own the changes introduced by the result extender.
	//! @tparam Function Pointer to the non-static member function (either internal or external) to add.
	//! @param t_name The name of the new function.
	//! @return An extender for the new function on success; an invalid extender otherwise.
	template<auto Function, typename U = T, typename = std::enable_if_t<!std::is_void_v<U>>>
	function_info_extender add_function(std::string_view t_name);

	//! @brief Add a new static member function to this type.
	//! This extender will own the changes introduced by the result extender.
	//! @tparam Function Pointer to the static member function (either internal or external) to add.
	//! @param t_name The name of the new function.
	//! @return An extender for the new function on success; an invalid extender otherwise.
	template<auto Function, typename U = T, typename = std::enable_if_t<!std::is_void_v<U>>>
	function_info_extender add_static_function(std::string_view t_name);

	//! @brief Add a new constructor to this type.
	//! This extender will own the changes introduced by the result extender.
	//! @tparam Args Types of the constructor arguments.
	//! @param t_name The name of the new function.
	//! @return An extender for the new function on success; an invalid extender otherwise.
	template<typename ...Args, typename U = T, typename = std::enable_if_t<!std::is_void_v<U>>>
	function_info_extender add_constructor(std::string_view t_name);

	//! @brief Get an extender for an existing variable.
	//! This extender will own the changes introduced by the result extender.
	//! @tparam Variable Pointer to the member variable.
	//! @return A valid extender for the variable on success; an invalid extender otherwise.
	template<auto Variable, typename U = T, typename = std::enable_if_t<std::is_class_v<U>>>
	variable_info_extender get_variable();

	//! @brief Get an extender for an existing non-static member function.
	//! This extender will own the changes introduced by the result extender.
	//! @tparam Function Pointer to the non-static member function (either internal or external).
	//! @return A valid extender for the function on success; an invalid extender otherwise.
	template<auto Function, typename U = T, typename = std::enable_if_t<!std::is_void_v<U>>>
	function_info_extender get_function();

	//! @brief Get an extender for an existing static member function.
	//! This extender will own the changes introduced by the result extender.
	//! @tparam Function Pointer to the static member function (either internal or external).
	//! @return A valid extender for the function on success; an invalid extender otherwise.
	template<auto Function, typename U = T, typename = std::enable_if_t<!std::is_void_v<U>>>
	function_info_extender get_static_function();

	//! @brief Get an extender for an existing constructor.
	//! This extender will own the changes introduced by the result extender.
	//! @tparam Args Types of the constructor arguments.
	//! @return A valid extender for the function on success; false otherwise.
	template<typename ...Args, typename U = T, typename = std::enable_if_t<!std::is_void_v<U>>>
	function_info_extender get_constructor();

	using type_info_extender::is_valid;
	using type_info_extender::add_data;
	using type_info_extender::add_custom_data;
	using type_info_extender::operator bool;

	cpp_type_info_extender& operator=(cpp_type_info_extender const&) = default;
	cpp_type_info_extender& operator=(cpp_type_info_extender&&) noexcept;

private:
	template<typename BaseClass, typename U = T, typename = std::enable_if_t<std::is_class_v<U>>>
	static void const volatile* type_cast(info::type_info const&, type t_type, bool t_upcast, void const volatile* t_object);

	template<auto Variable, typename U = T, typename = std::enable_if_t<std::is_class_v<U>>>
	static operations::variable_access make_non_static_access_proxy();

	template<auto Function, typename ...Args, std::size_t ...Indices>
	static operations::function_invoke make_non_static_invoke_proxy(traits::type_list<Args...>, std::index_sequence<Indices...>);

	template<typename ...Args, std::size_t ...Indices>
	static operations::function_invoke make_constructor_proxy(traits::type_list<Args...>, std::index_sequence<Indices...>);

	template<auto Variable, typename U = T, typename = std::enable_if_t<std::is_class_v<U>>>
	info::variable_info* add_variable_info(std::string_view t_name);

	template<auto Function, typename U = T, typename = std::enable_if_t<!std::is_void_v<U>>>
	info::function_info* add_function_info(std::string_view t_name);

	template<auto Function, typename U = T, typename = std::enable_if_t<!std::is_void_v<U>>>
	info::function_info* add_static_function_info(std::string_view t_name);

	template<typename ...Args, typename U = T, typename = std::enable_if_t<!std::is_void_v<U>>>
	info::function_info* add_constructor_info(std::string_view t_name);
};

}

#include "cpp_type_info_extender.inl"
