//!
//! \file   km/rtti/extensions/cpp_type_info_extender.inl
//! \author KanjiMachine
//! \brief  Extender for native C++ types.
//!

#pragma once

#include "cpp_type_info_extender.h"

// C++
#include <array>
#include <memory>

// km.common
#include <km/span_utils.h>

#include "function_info_extender.h"
#include "variable_info_extender.h"
#include "../info/function_info.h"
#include "../info/variable_info.h"
#include "../system.h"
#include "../_cpp/functions.h"
#include "../_cpp/types.h"
#include "../_cpp/variables.h"

namespace km::rtti::extensions
{

template<typename T>
cpp_type_info_extender<T>::cpp_type_info_extender(token const& t_token) :
	type_info_extender{ t_token, _cpp_type::get_info<T>() }
{
}

template<typename T>
cpp_type_info_extender<T>::cpp_type_info_extender(cpp_type_info_extender&& t_other) noexcept :
	type_info_extender{ std::move(t_other) }
{
}

template<typename T>
template<typename U, std::enable_if_t<std::is_enum_v<U>>*>
bool cpp_type_info_extender<T>::add_enumerators(span<std::tuple<T, const_string_view> const> t_enumerators)
{
	if (is_valid())
	{
		for (auto const& [value, name] : t_enumerators)
		{
			_cpp_type::add_enumerator(get_info(), &value, name);
		}
		return true;
	}
	return false;
}

template<typename T>
template<typename ...BaseClasses, typename U, std::enable_if_t<traits::can_set_base_classes_v<U, BaseClasses...>>*>
bool cpp_type_info_extender<T>::set_base_classes()
{
	const std::array<info::base_class_info, sizeof...(BaseClasses)> base_classes{ info::base_class_info{ query_type<BaseClasses>(), &type_cast<BaseClasses> }... };
	return type_info_extender::set_base_classes(to_span(base_classes));
}

template<typename T>
template<auto V, typename U, std::enable_if_t<traits::can_add_variable_v<U, V>>*>
variable_info_extender cpp_type_info_extender<T>::add_variable(const_string_view t_name)
{
	return variable_info_extender{ get_token(), add_variable_info<V>(t_name) };
}

template<typename T>
template<auto V, typename U, std::enable_if_t<traits::can_add_static_variable_v<U, V>>*>
variable_info_extender cpp_type_info_extender<T>::add_static_variable(const_string_view t_name)
{
	return variable_info_extender{ get_token(), add_static_variable_info<V>(t_name) };
}

template<typename T>
template<auto F, typename U, std::enable_if_t<traits::can_add_function_v<U, F>>*>
function_info_extender cpp_type_info_extender<T>::add_function(const_string_view t_name)
{
	return function_info_extender{ get_token(), add_function_info<F>(t_name) };
}

template<typename T>
template<auto F, typename U, std::enable_if_t<traits::can_add_static_function_v<U, F>>*>
function_info_extender cpp_type_info_extender<T>::add_static_function(const_string_view t_name)
{
	return function_info_extender{ get_token(), add_static_function_info<F>(t_name) };
}

template<typename T>
template<typename ...Args, typename U, std::enable_if_t<traits::can_add_constructor_v<U, Args...>>*>
function_info_extender cpp_type_info_extender<T>::add_constructor(const_string_view t_name)
{
	return function_info_extender{ get_token(), add_constructor_info<Args...>(t_name) };
}

template<typename T>
template<typename DataDefinition, typename ...Arguments, std::enable_if_t<traits::is_data_definition_for_type_constructible_with_arguments_v<T, DataDefinition, Arguments...>>*>
bool cpp_type_info_extender<T>::add_data(Arguments&& ...t_arguments)
{
	if constexpr (std::is_constructible_v<typename DataDefinition::data_type, implicit_type_argument_tag<T>&&, Arguments&&...>)
	{
		return type_info_extender::add_data<DataDefinition>(implicit_type_argument_tag<T>{}, std::forward<Arguments>(t_arguments)...);
	}
	else
	{
		return type_info_extender::add_data<DataDefinition>(std::forward<Arguments>(t_arguments)...);
	}
}

template<typename T>
cpp_type_info_extender<T>& cpp_type_info_extender<T>::operator=(cpp_type_info_extender&& t_other) noexcept
{
	type_info_extender::operator=(std::move(t_other));
	return *this;
}

template<typename T>
template<typename BaseClass, typename U, std::enable_if_t<std::is_class_v<U>>*>
void const* cpp_type_info_extender<T>::type_cast(info::type_info const&, type, bool t_downcast, void const* t_object)
{
	static_assert(std::is_base_of_v<BaseClass, T>, "BaseClass must be a (public) base class of type T. Make sure T is a complete type.");

	if (t_downcast)
	{
		return static_cast<T const*>(reinterpret_cast<BaseClass const*>(t_object));
	}
	else
	{
		return static_cast<BaseClass const*>(reinterpret_cast<T const*>(t_object));
	}
}

template<typename T>
template<auto V, typename U, std::enable_if_t<std::is_class_v<U>>*>
operations::variable_access cpp_type_info_extender<T>::make_non_static_access_proxy()
{
	return
		[](info::variable_info const&, void const* t_object) -> void const volatile*
		{
			return std::addressof(static_cast<T const*>(t_object)->*V);
		};
}

template<typename T>
template<auto F, typename ...Args, std::size_t ...Indices>
operations::function_invoke cpp_type_info_extender<T>::make_non_static_invoke_proxy(traits::type_list<Args...>, std::index_sequence<Indices...>)
{
	using function_pointer_type = std::decay_t<decltype(F)>;
	using function_traits = traits::nonstatic_member_function_traits<function_pointer_type>;

	// object_cvr_type is forced to lvalue if it's not a reference type.
	using object_cvr_type = std::conditional_t<
		std::is_reference_v<typename function_traits::object_cvr_type>,
		typename function_traits::object_cvr_type,
		std::add_lvalue_reference_t<typename function_traits::object_cvr_type>
	>;
	using object_cv_type = std::remove_reference_t<object_cvr_type>;
	using return_type = typename function_traits::return_type;
	static_assert(std::is_same_v<traits::type_list<Args...>, typename function_traits::arguments_types>);

	return [](info::function_info const&, void* t_return_value, void* t_this, span<void* const> t_arguments) -> void const volatile*
	{
		constexpr bool is_member = std::is_member_function_pointer_v<function_pointer_type>;
		if constexpr (std::is_void_v<return_type>)
		{
			// The function has no return value; return nullptr.
			if constexpr (is_member)
			{
				(static_cast<object_cvr_type>(*static_cast<object_cv_type*>(t_this)).*F)(std::forward<Args>(*static_cast<std::remove_reference_t<Args>*>(t_arguments[Indices]))...);
			}
			else
			{
				(*F)(static_cast<object_cvr_type>(*static_cast<object_cv_type*>(t_this)), std::forward<Args>(*static_cast<std::remove_reference_t<Args>*>(t_arguments[Indices]))...);
			}
			return nullptr;
		}
		else if constexpr (std::is_lvalue_reference_v<return_type>)
		{
			// Return a pointer to the referenced object.
			if constexpr (is_member)
			{
				return &((static_cast<object_cvr_type>(*static_cast<object_cv_type*>(t_this)).*F)(std::forward<Args>(*static_cast<std::remove_reference_t<Args>*>(t_arguments[Indices]))...));
			}
			else
			{
				return &((*F)(static_cast<object_cvr_type>(*static_cast<object_cv_type*>(t_this)), std::forward<Args>(*static_cast<std::remove_reference_t<Args>*>(t_arguments[Indices]))...));
			}
		}
		else
		{
			// Perform in-place construction of the return value on t_return_value.
			if constexpr (is_member)
			{
				return ::new (t_return_value) return_type((static_cast<object_cvr_type>(*static_cast<object_cv_type*>(t_this)).*F)(std::forward<Args>(*static_cast<std::remove_reference_t<Args>*>(t_arguments[Indices]))...));
			}
			else
			{
				return ::new (t_return_value) return_type((*F)(static_cast<object_cvr_type>(*static_cast<object_cv_type*>(t_this)), std::forward<Args>(*static_cast<std::remove_reference_t<Args>*>(t_arguments[Indices]))...));
			}
		}
	};
}

template<typename T>
template<typename ...Args, std::size_t ...Indices>
operations::function_invoke cpp_type_info_extender<T>::make_constructor_proxy(km::traits::type_list<Args...>, std::index_sequence<Indices...>)
{
	return
		[](info::function_info const&, void* t_return_value, void* t_this, span<void* const> t_arguments) -> void const volatile*
		{
			// Perform in-place construction of the new value on t_return_value.
			return ::new (t_return_value) T(std::forward<Args>(*static_cast<std::remove_reference_t<Args>*>(t_arguments[Indices]))...);
		};
}

template<typename T>
template<auto V, typename U, std::enable_if_t<traits::can_add_variable_v<U, V>>*>
info::variable_info* cpp_type_info_extender<T>::add_variable_info(const_string_view t_name)
{
	static_assert(V != nullptr, "V must be non-null.");
	using variable_pointer_type = std::decay_t<decltype(V)>;

	if (!is_valid())
	{
		return nullptr;
	}

	auto variable_info = std::make_unique<info::variable_info>(query_type<T>());
	variable_info->set_name(t_name);
	variable_info->set_traits(info::variable_trait::none);
	variable_info->set_type(query_cvr_type<typename traits::member_object_traits<variable_pointer_type>::type>());
	variable_info->set_access_proxy(make_non_static_access_proxy<V>());

	return type_info_extender::add_variable_info(std::move(variable_info));
}

template<typename T>
template<auto V, typename U, std::enable_if_t<traits::can_add_static_variable_v<U, V>>*>
info::variable_info* cpp_type_info_extender<T>::add_static_variable_info(const_string_view t_name)
{
	static_assert(V != nullptr, "V must be non-null.");
	using variable_pointer_type = std::decay_t<decltype(V)>;

	if (!is_valid())
	{
		return nullptr;
	}

	auto variable_info = std::make_unique<info::variable_info>(query_type<T>());
	variable_info->set_name(t_name);
	variable_info->set_traits(info::variable_trait::is_static);
	variable_info->set_type(query_cvr_type<std::remove_pointer_t<variable_pointer_type>>());
	variable_info->set_access_proxy(&_cpp_var::access_proxy<V>);

	return type_info_extender::add_variable_info(std::move(variable_info));
}

template<typename T>
template<auto F, typename U, std::enable_if_t<traits::can_add_function_v<U, F>>*>
info::function_info* cpp_type_info_extender<T>::add_function_info(const_string_view t_name)
{
	static_assert(F != nullptr, "F must be non-null.");
	using function_pointer_type = std::decay_t<decltype(F)>;
	using function_traits = traits::nonstatic_member_function_traits<function_pointer_type>;

	// The object type must match.
	static_assert(std::is_same_v<typename function_traits::object_type, T>, "F is not a non-static member function of this type.");

	if (!is_valid())
	{
		return nullptr;
	}

	auto function_info = std::make_unique<info::function_info>(query_type<T>());
	function_info->set_name(t_name);
	function_info->set_traits(
		(info::function_trait::is_const * std::is_const_v<std::remove_reference_t<typename function_traits::object_cvr_type>>) |
		(info::function_trait::is_volatile * std::is_volatile_v<std::remove_reference_t<typename function_traits::object_cvr_type>>) |
		(info::function_trait::is_noexcept * function_traits::is_noexcept)
	);
	function_info->set_return_type(query_cvr_type<typename function_traits::return_type>());
	_cpp_fun::init_formal_arguments_info(*function_info, typename function_traits::arguments_types{});
	function_info->set_invoke_proxy(make_non_static_invoke_proxy<F>(typename function_traits::arguments_types{}, std::make_index_sequence<function_traits::arguments_types::size>{}));

	return type_info_extender::add_function_info(std::move(function_info));
}

template<typename T>
template<auto F, typename U, std::enable_if_t<traits::can_add_static_function_v<U, F>>*>
info::function_info* cpp_type_info_extender<T>::add_static_function_info(const_string_view t_name)
{
	static_assert(F != nullptr, "Function must be non-null.");
	using function_pointer_type = std::decay_t<decltype(F)>;
	using function_traits = traits::function_traits<function_pointer_type>;

	if (!is_valid())
	{
		return nullptr;
	}

	auto function_info = std::make_unique<info::function_info>(query_type<T>());
	function_info->set_name(t_name);
	function_info->set_traits(
		info::function_trait::is_static |
		(info::function_trait::is_noexcept * function_traits::is_noexcept)
	);
	function_info->set_return_type(query_cvr_type<typename function_traits::return_type>());
	_cpp_fun::init_formal_arguments_info(*function_info, typename function_traits::arguments_types{});
	function_info->set_invoke_proxy(_cpp_fun::make_invoke_proxy<F>(typename function_traits::arguments_types{}, std::make_index_sequence<function_traits::arguments_types::size>{}));

	return type_info_extender::add_function_info(std::move(function_info));
}

template<typename T>
template<typename ...Args, typename U, std::enable_if_t<traits::can_add_constructor_v<U, Args...>>*>
info::function_info* cpp_type_info_extender<T>::add_constructor_info(const_string_view t_name)
{
	using arguments_type_list = traits::type_list<Args...>;

	if (!is_valid())
	{
		return nullptr;
	}

	auto function_info = std::make_unique<info::function_info>(query_type<T>());
	function_info->set_name(t_name);
	// Constructors are static functions.
	function_info->set_traits(
		info::function_trait::is_static |
		(info::function_trait::is_noexcept * std::is_nothrow_constructible_v<T, Args...>)
	);
	function_info->set_return_type(query_cvr_type<T>());
	_cpp_fun::init_formal_arguments_info(*function_info, arguments_type_list{});
	function_info->set_invoke_proxy(make_constructor_proxy(arguments_type_list{}, std::make_index_sequence<arguments_type_list::size>{}));

	return type_info_extender::add_function_info(std::move(function_info));
}

}
