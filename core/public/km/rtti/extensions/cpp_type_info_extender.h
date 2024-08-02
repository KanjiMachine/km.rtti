//!
//! \file   km/rtti/extensions/cpp_type_info_extender.h
//! \author KanjiMachine
//! \brief  Extender for native C++ types.
//!

#pragma once

// C++
#include <type_traits>
#include <tuple>

// km.common
#include <km/span.h>
#include <km/string_view.h>
#include <km/traits.h>

#include "../data.h"
#include "cpp_data.h"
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

namespace km::rtti
{

namespace traits
{

using namespace km::rtti;

//! \brief Trait class for external member functions.
//! \details External member functions are static member functions or global functions that take an explicit '*this' parameter as first argument by (lvalue or rvalue) reference.
//! \tparam T The function's type.
template<typename T>
struct external_member_function_traits
{
	static constexpr bool is_valid = false;
};

template<typename Object, typename ReturnType, typename ...Args>
struct external_member_function_traits<ReturnType(*)(Object&, Args...)>
{
	static constexpr bool is_valid = true;

	using object_type = std::remove_cv_t<Object>;
	using object_cvr_type = std::add_lvalue_reference_t<Object>;
	using return_type = ReturnType;
	using arguments_types = traits::type_list<Args...>;
	using function_type = ReturnType(Args...);
	static constexpr bool is_noexcept = false;
};

template<typename Object, typename ReturnType, typename ...Args>
struct external_member_function_traits<ReturnType(*)(Object&&, Args...)>
{
	static constexpr bool is_valid = true;

	using object_type = std::remove_cv_t<Object>;
	using object_cvr_type = std::add_rvalue_reference_t<Object>;
	using return_type = ReturnType;
	using arguments_types = traits::type_list<Args...>;
	using function_type = ReturnType(Args...);
	static constexpr bool is_noexcept = false;
};

template<typename Object, typename ReturnType, typename ...Args>
struct external_member_function_traits<ReturnType(*)(Object&, Args...) noexcept>
{
	static constexpr bool is_valid = true;

	using object_type = std::remove_cv_t<Object>;
	using object_cvr_type = std::add_lvalue_reference_t<Object>;
	using return_type = ReturnType;
	using arguments_types = traits::type_list<Args...>;
	using function_type = ReturnType(Args...);
	static constexpr bool is_noexcept = true;
};

template<typename Object, typename ReturnType, typename ...Args>
struct external_member_function_traits<ReturnType(*)(Object&&, Args...) noexcept>
{
	static constexpr bool is_valid = true;

	using object_type = std::remove_cv_t<Object>;
	using object_cvr_type = std::add_rvalue_reference_t<Object>;
	using return_type = ReturnType;
	using arguments_types = traits::type_list<Args...>;
	using function_type = ReturnType(Args...);
	static constexpr bool is_noexcept = true;
};

//! \brief Compile-time boolean constant equal to true iff the function type is an external member function.
//! \tparam T The function's type.
template<typename T>
constexpr bool is_external_member_function_v = external_member_function_traits<T>::is_valid;

//! \brief Trait class that augments 'km::traits::member_function_traits' with support for external member functions.
template<typename T>
struct nonstatic_member_function_traits : std::conditional_t<
	is_external_member_function_v<T>,
	external_member_function_traits<T>,
	member_function_traits<T>
> {};

//! \brief Trait class that determines whether cpp_type_info_extender::set_base_classes() can be called with the provided template arguments.
//! \tparam T The type extended by cpp_type_info_extender.
//! \tparam ...BaseClasses The base classes to add.
template<typename T, typename ...BaseClasses>
struct can_set_base_classes : std::conjunction<
	std::is_class<T>,
	std::bool_constant<(std::is_base_of_v<BaseClasses, T> && ...)>
> {};

//! \brief Compile-time boolean constant equal to true iff cpp_type_info_extender::set_base_classes() can be called with the provided template arguments.
//! \tparam T The type extended by cpp_type_info_extender.
//! \tparam ...BaseClasses The base classes to add.
template<typename T, typename ...BaseClasses>
constexpr bool can_set_base_classes_v = can_set_base_classes<T, BaseClasses...>::value;

//! \brief Trait class that determines whether cpp_type_info_extender::add_variable() can be called with the provided template arguments.
//! \tparam T The type extended by cpp_type_info_extender.
//! \tparam V The non-static member variable to add.
template<typename T, auto V>
struct can_add_variable : std::conjunction<
	std::is_class<T>,
	std::is_same<typename member_object_traits<std::decay_t<decltype(V)>>::object_type, T>
> {};

//! \brief Compile-time boolean constant equal to true iff cpp_type_info_extender::add_variable() can be called with the provided template arguments.
//! \tparam T The type extended by cpp_type_info_extender.
//! \tparam V The non-static member variable to add.
template<typename T, auto V>
constexpr bool can_add_variable_v = can_add_variable<T, V>::value;

//! \brief Trait class that determines whether cpp_type_info_extender::add_static_variable() can be called with the provided template arguments.
//! \tparam T The type extended by cpp_type_info_extender.
//! \tparam V The static member variable to add.
template<typename T, auto V>
struct can_add_static_variable : std::conjunction<
	std::is_class<T>,
	is_object_pointer<std::decay_t<decltype(V)>>
> {};

//! \brief Compile-time boolean constant equal to true iff cpp_type_info_extender::add_static_variable() can be called with the provided template arguments.
//! \tparam T The type extended by cpp_type_info_extender.
//! \tparam V The static member variable to add.
template<typename T, auto V>
constexpr bool can_add_static_variable_v = can_add_static_variable<T, V>::value;

//! \brief Trait class that determines whether cpp_type_info_extender::add_function() can be called with the provided template arguments.
//! \tparam T The type extended by cpp_type_info_extender.
//! \tparam F The non-static member function to add.
template<typename T, auto F>
struct can_add_function : std::conjunction<
	std::negation<std::is_void<T>>,
	std::is_same<typename nonstatic_member_function_traits<std::decay_t<decltype(F)>>::object_type, T>
> {};

//! \brief Compile-time boolean constant equal to true iff cpp_type_info_extender::add_function() can be called with the provided template arguments.
//! \tparam T The type extended by cpp_type_info_extender.
//! \tparam F The non-static member function to add.
template<typename T, auto F>
constexpr bool can_add_function_v = can_add_function<T, F>::value;

//! \brief Trait class that determines whether cpp_type_info_extender::add_static_function() can be called with the provided template arguments.
//! \tparam T The type extended by cpp_type_info_extender.
//! \tparam F The static member function to add.
template<typename T, auto F>
struct can_add_static_function : std::conjunction<
	std::negation<std::is_void<T>>,
	is_function_pointer<std::decay_t<decltype(F)>>
> {};

//! \brief Compile-time boolean constant equal to true iff cpp_type_info_extender::add_static_function() can be called with the provided template arguments.
//! \tparam T The type extended by cpp_type_info_extender.
//! \tparam F The static member function to add.
template<typename T, auto F>
constexpr bool can_add_static_function_v = can_add_static_function<T, F>::value;

//! \brief Trait class that determines whether cpp_type_info_extender::add_constructor() can be called with the provided template arguments.
//! \tparam T The type extended by cpp_type_info_extender.
//! \tparam ...Args The constructor's arguments types.
template<typename T, typename ...Args>
struct can_add_constructor : std::conjunction<
	std::negation<std::is_void<T>>,
	std::is_constructible<T, Args...>
> {};

//! \brief Compile-time boolean constant equal to true iff cpp_type_info_extender::add_constructor() can be called with the provided template arguments.
//! \tparam T The type extended by cpp_type_info_extender.
//! \tparam ...Args The constructor's arguments types.
template<typename T, typename ...Args>
constexpr bool can_add_constructor_v = can_add_constructor<T, Args...>::value;

template<typename T, typename DataDefinition, typename ...Arguments>
struct is_data_definition_for_type_constructible_with_arguments : std::conjunction<
	is_data_definition<DataDefinition>,
	std::disjunction<
		std::is_constructible<typename DataDefinition::data_type, extensions::implicit_type_argument_tag<T>&&, Arguments&&...>,
		std::is_constructible<typename DataDefinition::data_type, Arguments&&...>
	>
> {};

template<typename T, typename DataDefinition, typename ...Arguments>
constexpr bool is_data_definition_for_type_constructible_with_arguments_v = is_data_definition_for_type_constructible_with_arguments<T, DataDefinition, Arguments...>::value;

}

namespace extensions
{

//! \brief Extender for native C++ types.
template<typename T>
class cpp_type_info_extender final : protected type_info_extender
{
	static_assert(traits::is_unqualified_v<T>, "km::rtti::extensions::cpp_type_info_extender: T must be an unqualified type.");

public:
	//! \brief Create a native type info extender.
	//! \param t_token The token that the extender will use.
	explicit cpp_type_info_extender(token const& t_token);

	cpp_type_info_extender(cpp_type_info_extender const&) = default;
	cpp_type_info_extender(cpp_type_info_extender&&) noexcept;

	//! \brief Add enumerators to this enumeration type.
	//! \param t_enumerators Span holding information about the enumerators to add, in the form of a Value-Name tuple.
	//! \return true on success; false otherwise.
	template<typename U = T, std::enable_if_t<std::is_enum_v<U>>* = nullptr>
	bool add_enumerators(span<std::tuple<T, const_string_view> const> t_enumerators);

	//! \brief Set the base classes of this class type.
	//! \tparam ...BaseClasses The base classes; they must be (public) base classes of type T.
	//! \return true on success; false otherwise.
	template<typename ...BaseClasses, typename U = T, std::enable_if_t<traits::can_set_base_classes_v<U, BaseClasses...>>* = nullptr>
	bool set_base_classes();

	//! \brief Add a variable to this class type.
	//! \details The variable must be a non-static member variable of class T.
	//! \tparam V Pointer to the member variable to add.
	//! \param t_name The name of the variable.
	//! \return An extender for the variable on success; an invalid extender otherwise.
	template<auto V, typename U = T, std::enable_if_t<traits::can_add_variable_v<U, V>>* = nullptr>
	variable_info_extender add_variable(const_string_view t_name);

	//! \brief Add a static variable to this class type.
	//! \details The variable must be either a static member variable of any class type, or a global variable.
	//! \tparam V Pointer to the member variable to add.
	//! \param t_name The name of the variable.
	//! \return An extender for the variable on success; an invalid extender otherwise.
	template<auto V, typename U = T, std::enable_if_t<traits::can_add_static_variable_v<U, V>>* = nullptr>
	variable_info_extender add_static_variable(const_string_view t_name);

	//! \brief Add a non-static member function to this type.
	//! \details The function must be either a non-static member function of class T, or an external member function of type T.
	//! \tparam F Pointer to the non-static member function (either internal or external) to add.
	//! \param t_name The name of the function.
	//! \return An extender for the function on success; an invalid extender otherwise.
	template<auto F, typename U = T, std::enable_if_t<traits::can_add_function_v<U, F>>* = nullptr>
	function_info_extender add_function(const_string_view t_name);

	//! \brief Add a static member function to this type.
	//! \details The function must be either a static member function of any class type, or a global function.
	//! \tparam F Pointer to the static member function (either internal or external) to add.
	//! \param t_name The name of the function.
	//! \return An extender for the function on success; an invalid extender otherwise.
	template<auto F, typename U = T, std::enable_if_t<traits::can_add_static_function_v<U, F>>* = nullptr>
	function_info_extender add_static_function(const_string_view t_name);

	//! \brief Add a constructor to this type.
	//! \details Type T must be (public) constructible with the given arguments types.
	//! \tparam ...Args Types of the constructor arguments.
	//! \param t_name The name of the function.
	//! \return An extender for the function on success; an invalid extender otherwise.
	template<typename ...Args, typename U = T, std::enable_if_t<traits::can_add_constructor_v<U, Args...>>* = nullptr>
	function_info_extender add_constructor(const_string_view t_name);

	//! \brief Attach data based on a data definition.
	//! \details An additional argument of type 'implicit_type_argument_tag<T>' will be forwarded as first argument if the data type's constructor supports it.
	//! \tparam DataDefinition The data definition to use.
	//! \param t_arguments Parameters to forward to the data object constructor.
	//! \return true on success; false otherwise.
	template<typename DataDefinition, typename ...Arguments, std::enable_if_t<traits::is_data_definition_for_type_constructible_with_arguments_v<T, DataDefinition, Arguments...>>* = nullptr>
	bool add_data(Arguments&& ...t_arguments);

	using type_info_extender::dont_use_object_local_storage;
	using type_info_extender::is_valid;
	using type_info_extender::add_custom_data;
	using type_info_extender::operator bool;

	cpp_type_info_extender& operator=(cpp_type_info_extender const&) = default;
	cpp_type_info_extender& operator=(cpp_type_info_extender&&) noexcept;

private:
	template<typename BaseClass, typename U = T, std::enable_if_t<std::is_class_v<U>>* = nullptr>
	static void const* type_cast(info::type_info const&, type t_type, bool t_upcast, void const* t_object);

	template<auto V, typename U = T, std::enable_if_t<std::is_class_v<U>>* = nullptr>
	static operations::variable_access make_non_static_access_proxy();

	template<auto F, typename ...Args, std::size_t ...Indices>
	static operations::function_invoke make_non_static_invoke_proxy(traits::type_list<Args...>, std::index_sequence<Indices...>);

	template<typename ...Args, std::size_t ...Indices>
	static operations::function_invoke make_constructor_proxy(traits::type_list<Args...>, std::index_sequence<Indices...>);

	template<auto V, typename U = T, std::enable_if_t<traits::can_add_variable_v<U, V>>* = nullptr>
	info::variable_info* add_variable_info(const_string_view t_name);

	template<auto V, typename U = T, std::enable_if_t<traits::can_add_static_variable_v<U, V>>* = nullptr>
	info::variable_info* add_static_variable_info(const_string_view t_name);

	template<auto F, typename U = T, std::enable_if_t<traits::can_add_function_v<U, F>>* = nullptr>
	info::function_info* add_function_info(const_string_view t_name);

	template<auto F, typename U = T, std::enable_if_t<traits::can_add_static_function_v<U, F>>* = nullptr>
	info::function_info* add_static_function_info(const_string_view t_name);

	template<typename ...Args, typename U = T, std::enable_if_t<traits::can_add_constructor_v<U, Args...>>* = nullptr>
	info::function_info* add_constructor_info(const_string_view t_name);
};

}

}

#include "cpp_type_info_extender.inl"
