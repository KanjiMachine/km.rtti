//!
//! @file   km/rtti/extenders/native_type_info_extender.inl
//! @author KanjiMachine
//! @brief  Extender for native C++ types.
//!

#pragma once

#include "native_type_info_extender.h"

// C++
#include <array>
#include <memory>
#include <string_view>
#include <type_traits>

// km.common
#include <km/span_utils.h>
#include <km/traits.h>

#include "function_info_extender.h"
#include "variable_info_extender.h"
#include "../info/function_info.h"
#include "../info/variable_info.h"
#include "../system.h"

namespace km::rtti::extenders
{

namespace detail_native_type_info_extender
{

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
	using argument_types = traits::type_list<Args...>;
	using function_type = ReturnType(Args...);
	static constexpr bool object_is_const = std::is_const_v<Object>;
	static constexpr bool object_is_volatile = std::is_volatile_v<Object>;
	static constexpr bool object_is_reference = true;
	static constexpr bool object_is_rvalue_eference = false;
};

template<typename Object, typename ReturnType, typename ...Args>
struct external_member_function_traits<ReturnType(*)(Object&&, Args...)>
{
	static constexpr bool is_valid = true;

	using object_type = std::remove_cv_t<Object>;
	using object_cvr_type = std::add_rvalue_reference_t<Object>;
	using return_type = ReturnType;
	using argument_types = traits::type_list<Args...>;
	using function_type = ReturnType(Args...);
	static constexpr bool object_is_const = std::is_const_v<Object>;
	static constexpr bool object_is_volatile = std::is_volatile_v<Object>;
	static constexpr bool object_is_reference = true;
	static constexpr bool object_is_rvalue_eference = true;
};

template<typename T>
constexpr bool is_external_member_function_v = external_member_function_traits<T>::is_valid;

//! @brief Helper that provides the correct function traits class for the given function pointer type.
//! It works with non-static member functions (only for class types) and external member functions (static member/global functions
//! with an explicit 'this' parameter as first argument).
template<typename T>
using non_static_member_function_traits_t = std::conditional_t<
	std::is_member_function_pointer_v<T>,
	traits::member_function_traits<T>,
	std::conditional_t<
		is_external_member_function_v<T>,
		external_member_function_traits<T>,
		void
	>
>;

}

template<typename T>
native_type_info_extender<T>::native_type_info_extender() :
	type_info_extender{ get_native_info() }
{
}

template<typename T>
native_type_info_extender<T>::~native_type_info_extender()
{
}

template<typename T>
template<typename, typename>
bool native_type_info_extender<T>::add_enumerators(span<std::tuple<T, std::string_view> const> t_enumerators)
{
	auto const info = static_cast<detail_rtti::_impl::native_enumeration_type_info<T>*>(get_info());
	if (info == nullptr)
	{
		return false;
	}

	return info->add_enumerators(t_enumerators);
}

template<typename T>
template<typename ...BaseClasses, typename, typename>
bool native_type_info_extender<T>::set_base_classes()
{
	static_assert((std::is_base_of_v<BaseClasses, T> && ...), "BaseClasses must be base classes of type T. Make sure T is a complete type.");
	const std::array<info::base_class_info, sizeof...(BaseClasses)> base_classes{ info::base_class_info{ query_type<BaseClasses>(), &type_cast<BaseClasses> }... };
	return type_info_extender::set_base_classes(to_span(base_classes));
}

template<typename T>
template<auto Variable, typename, typename>
variable_info_extender native_type_info_extender<T>::add_variable(std::string_view t_name)
{
	return variable_info_extender{ add_variable_info<Variable>(t_name), get_owner() };
}

template<typename T>
template<auto Function, typename, typename>
function_info_extender native_type_info_extender<T>::add_function(std::string_view t_name)
{
	return function_info_extender{ add_function_info<Function>(t_name), get_owner() };
}

template<typename T>
template<auto Function, typename, typename>
function_info_extender native_type_info_extender<T>::add_static_function(std::string_view t_name)
{
	return function_info_extender{ add_static_function_info<Function>(t_name), get_owner() };
}

template<typename T>
template<typename ...Args, typename, typename>
function_info_extender native_type_info_extender<T>::add_constructor(std::string_view t_name)
{
	return function_info_extender{ add_constructor_info<Args...>(t_name), get_owner() };
}

template<typename T>
template<auto Variable, typename, typename>
variable_info_extender native_type_info_extender<T>::get_variable()
{
	static_assert(Variable != nullptr, "Variable must be non-null.");
	using pointer_type = decltype(Variable);

	info::variable_info* variable_info = nullptr;
	info::type_info* const info = get_info();
	if (info)
	{
		operations::variable_access access_proxy = nullptr;
		if constexpr (std::is_member_object_pointer_v<pointer_type>)
		{
			access_proxy = make_non_static_access_proxy<Variable>();
		}
		else if constexpr (std::is_pointer_v<pointer_type>)
		{
			access_proxy = &detail_rtti::_impl::variable_access_proxy<Variable>;
		}
		else
		{
			static_assert(traits::static_error_v<pointer_type>, "Variable must be a static or non-static member object pointer.");
		}
		auto const it = std::find_if(
			info->get_variables().begin(),
			info->get_variables().end(),
			[access_proxy](info::type_info::variable_data const& t_data) { t_data.data->get_access_proxy() == access_proxy; });
		if (it != info->get_variables().end())
		{
			variable_info = it->data.get();
		}
	}

	return variable_info_extender{ variable_info, get_owner() };
}

template<typename T>
template<auto Function, typename, typename>
function_info_extender native_type_info_extender<T>::get_function()
{
	static_assert(Function != nullptr, "Function must be non-null.");
	using pointer_type = decltype(Function);

	using function_traits = detail_native_type_info_extender::non_static_member_function_traits_t<pointer_type>;
	static_assert(!std::is_void_v<function_traits>, "Function must be a pointer to a non-static member function or a static member/global function with 'this' as first argument.");

	// The object type must match.
	static_assert(std::is_same_v<typename function_traits::object_type, T>, "Function is not a non-static member function of this type.");

	info::function_info* function_info = nullptr;
	info::type_info* const info = get_info();
	if (info)
	{
		operations::function_invoke const invoke_proxy = make_non_static_invoke_proxy<Function>(typename function_traits::argument_types{}, std::make_index_sequence<function_traits::argument_types::size>{});
		auto const it = std::find_if(
			info->get_functions().begin(),
			info->get_functions().end(),
			[invoke_proxy](info::type_info::function_data const& t_data) { t_data.data->get_invoke_proxy() == invoke_proxy; });
		if (it != info->get_functions().end())
		{
			function_info = it->data.get();
		}
	}

	return function_info_extender{ function_info, get_owner() };
}

template<typename T>
template<auto Function, typename, typename>
function_info_extender native_type_info_extender<T>::get_static_function()
{
	static_assert(Function != nullptr, "Function must be non-null.");

	using function_pointer_type = decltype(Function);
	static_assert(std::is_pointer_v<function_pointer_type>, "Function must be a pointer to a static member function or a global function.");

	using function_traits = traits::function_traits<function_pointer_type>;

	info::function_info* function_info = nullptr;
	info::type_info* const info = get_info();
	if (info)
	{
		operations::function_invoke const invoke_proxy = detail_rtti::_impl::make_function_invoke_proxy<Function>(typename function_traits::argument_types{}, std::make_index_sequence<function_traits::argument_types::size>{});
		auto const it = std::find_if(
			info->get_functions().begin(),
			info->get_functions().end(),
			[invoke_proxy](info::type_info::function_data const& t_data) { t_data.data->get_invoke_proxy() == invoke_proxy; });
		if (it != info->get_functions().end())
		{
			function_info = it->data.get();
		}
	}

	return function_info_extender{ function_info, get_owner() };
}

template<typename T>
template<typename ...Args, typename, typename>
function_info_extender native_type_info_extender<T>::get_constructor()
{
	using arguments_type_list = traits::type_list<Args...>;

	info::function_info* function_info = nullptr;
	info::type_info* const info = get_info();
	if (info)
	{
		operations::function_invoke const invoke_proxy = make_constructor_proxy(arguments_type_list{}, std::make_index_sequence<arguments_type_list::size>{});
		auto const it = std::find_if(
			info->get_functions().begin(),
			info->get_functions().end(),
			[invoke_proxy](info::type_info::function_data const& t_data) { t_data.data->get_invoke_proxy() == invoke_proxy; });
		if (it != info->get_functions().end())
		{
			function_info = it->data.get();
		}
	}

	return function_info_extender{ function_info, get_owner() };
}

template<typename T>
void native_type_info_extender<T>::refresh()
{
	refresh_info(get_native_info());
}

template<typename T>
info::type_info* native_type_info_extender<T>::get_native_info()
{
	return detail_rtti::_impl::get_type_info<T>();
}

template<typename T>
template<typename BaseClass, typename, typename>
void const volatile* native_type_info_extender<T>::type_cast(info::type_info const&, type, bool t_upcast, void const volatile* t_object)
{
	static_assert(std::is_base_of_v<BaseClass, T>, "BaseClass must be a base class of type T. Make sure T is a complete type.");

	if (t_upcast)
	{
		return static_cast<BaseClass const volatile*>(reinterpret_cast<T const volatile*>(t_object));
	}
	else
	{
		return static_cast<T const volatile*>(reinterpret_cast<BaseClass const volatile*>(t_object));
	}
}

template<typename T>
template<auto Variable, typename, typename>
operations::variable_access native_type_info_extender<T>::make_non_static_access_proxy()
{
	return
		[](info::variable_info const&, void const volatile* t_object) -> void const volatile*
		{
			return std::addressof(static_cast<T const volatile*>(t_object)->*Variable);
		};
}

template<typename T>
template<auto Function, typename ...Args, std::size_t ...Indices>
operations::function_invoke native_type_info_extender<T>::make_non_static_invoke_proxy(traits::type_list<Args...>, std::index_sequence<Indices...>)
{
	using function_pointer_type = decltype(Function);
	using function_traits = detail_native_type_info_extender::non_static_member_function_traits_t<function_pointer_type>;
	static_assert(!std::is_void_v<function_traits>, "Function must be a pointer to a non-static member function or a static member/global function with 'this' as first argument.");

	// object_cvr_type is forced to lvalue if it's not a reference type.
	using object_cvr_type = std::conditional_t<
		function_traits::object_is_reference,
		typename function_traits::object_cvr_type,
		std::add_lvalue_reference_t<typename function_traits::object_cvr_type>
	>;
	using object_cv_type = std::remove_reference_t<object_cvr_type>;
	using return_type = typename function_traits::return_type;
	static_assert(std::is_same_v<traits::type_list<Args...>, typename function_traits::argument_types>);

	constexpr bool is_member = std::is_member_function_pointer_v<function_pointer_type>;

	return [](info::function_info const&, void* t_return_value, void* t_this, span<void* const> t_arguments) -> void const volatile*
	{
		if constexpr (std::is_void_v<return_type>)
		{
			// The function has no return value; return nullptr.
			if constexpr (is_member)
			{
				(static_cast<object_cvr_type>(*static_cast<object_cv_type*>(t_this)).*Function)(std::forward<Args>(*static_cast<std::remove_reference_t<Args>*>(t_arguments[Indices]))...);
			}
			else
			{
				(*Function)(static_cast<object_cvr_type>(*static_cast<object_cv_type*>(t_this)), std::forward<Args>(*static_cast<std::remove_reference_t<Args>*>(t_arguments[Indices]))...);
			}
			return nullptr;
		}
		else if constexpr (std::is_lvalue_reference_v<return_type>)
		{
			// Return a pointer to the referenced object.
			if constexpr (is_member)
			{
				return &((static_cast<object_cvr_type>(*static_cast<object_cv_type*>(t_this)).*Function)(std::forward<Args>(*static_cast<std::remove_reference_t<Args>*>(t_arguments[Indices]))...));
			}
			else
			{
				return &((*Function)(static_cast<object_cvr_type>(*static_cast<object_cv_type*>(t_this)), std::forward<Args>(*static_cast<std::remove_reference_t<Args>*>(t_arguments[Indices]))...));
			}
		}
		else
		{
			// Perform in-place construction of the return value on t_return_value.
			if constexpr (is_member)
			{
				return ::new (t_return_value) return_type((static_cast<object_cvr_type>(*static_cast<object_cv_type*>(t_this)).*Function)(std::forward<Args>(*static_cast<std::remove_reference_t<Args>*>(t_arguments[Indices]))...));
			}
			else
			{
				return ::new (t_return_value) return_type((*Function)(static_cast<object_cvr_type>(*static_cast<object_cv_type*>(t_this)), std::forward<Args>(*static_cast<std::remove_reference_t<Args>*>(t_arguments[Indices]))...));
			}
		}
	};
}

template<typename T>
template<typename ...Args, std::size_t ...Indices>
operations::function_invoke native_type_info_extender<T>::make_constructor_proxy(km::traits::type_list<Args...>, std::index_sequence<Indices...>)
{
	return [](info::function_info const&, void* t_return_value, void* t_this, span<void* const> t_arguments) -> void const volatile*
	{
		// Perform in-place construction of the new value on t_return_value.
		return ::new (t_return_value) T(std::forward<Args>(*static_cast<std::remove_reference_t<Args>*>(t_arguments[Indices]))...);
	};
}

template<typename T>
template<auto Variable, typename, typename>
info::variable_info* native_type_info_extender<T>::add_variable_info(std::string_view t_name)
{
	if (get_info() == nullptr)
	{
		return nullptr;
	}

	static_assert(Variable != nullptr, "Variable must be non-null.");
	using variable_pointer_type = decltype(Variable);

	auto variable_info = std::make_unique<info::variable_info>(query_type<T>());
	variable_info->set_name(t_name);
	if constexpr (std::is_member_object_pointer_v<variable_pointer_type>)
	{
		// Non-static member variable.
		variable_info->set_traits(info::variable_trait::none);
		variable_info->set_type(query_cvr_type<typename traits::member_object_traits<variable_pointer_type>::type>());
		variable_info->set_access_proxy(make_non_static_access_proxy<Variable>());
	}
	else if constexpr (std::is_pointer_v<variable_pointer_type>)
	{
		// Static member variable.
		// Note that there's no way to verify that the variable is a static member variable (e.g. it could be a global one).
		variable_info->set_traits(info::variable_trait::is_static);
		variable_info->set_type(query_cvr_type<std::remove_pointer_t<variable_pointer_type>>());
		variable_info->set_access_proxy(&detail_rtti::_impl::variable_access_proxy<Variable>);
	}
	else
	{
		static_assert(traits::static_error_v<variable_pointer_type>, "Variable must be a static or a non-static member object pointer.");
	}

	return type_info_extender::add_variable_info(std::move(variable_info));
}

template<typename T>
template<auto Function, typename, typename>
info::function_info* native_type_info_extender<T>::add_function_info(std::string_view t_name)
{
	static_assert(Function != nullptr, "Function must be non-null.");
	using function_pointer_type = decltype(Function);

	using function_traits = detail_native_type_info_extender::non_static_member_function_traits_t<function_pointer_type>;
	static_assert(!std::is_void_v<function_traits>, "Function must be a pointer to a non-static member function or a static member/global function with 'this' as first argument.");

	// The object type must match.
	static_assert(std::is_same_v<typename function_traits::object_type, T>, "Function is not a non-static member function of this type.");

	if (get_info() == nullptr)
	{
		return nullptr;
	}

	auto function_info = std::make_unique<info::function_info>(query_type<T>());
	function_info->set_name(t_name);
	function_info->set_traits(
		(info::function_trait::is_const * function_traits::object_is_const) |
		(info::function_trait::is_volatile * function_traits::object_is_volatile));
	function_info->set_return_type(query_cvr_type<typename function_traits::return_type>());
	detail_rtti::_impl::init_formal_arguments_info(*function_info, typename function_traits::argument_types{});
	function_info->set_invoke_proxy(make_non_static_invoke_proxy<Function>(typename function_traits::argument_types{}, std::make_index_sequence<function_traits::argument_types::size>{}));

	return type_info_extender::add_function_info(std::move(function_info));
}

template<typename T>
template<auto Function, typename, typename>
info::function_info* native_type_info_extender<T>::add_static_function_info(std::string_view t_name)
{
	static_assert(Function != nullptr, "Function must be non-null.");

	using function_pointer_type = decltype(Function);
	static_assert(std::is_pointer_v<function_pointer_type>, "Function must be a pointer t a static member function or a global function.");

	using function_traits = km::traits::function_traits<function_pointer_type>;

	if (get_info() == nullptr)
	{
		return nullptr;
	}

	auto function_info = std::make_unique<info::function_info>(query_type<T>());
	function_info->set_name(t_name);
	function_info->set_traits(info::function_trait::is_static);
	function_info->set_return_type(query_cvr_type<typename function_traits::return_type>());
	detail_rtti::_impl::init_formal_arguments_info(*function_info, typename function_traits::argument_types{});
	function_info->set_invoke_proxy(detail_rtti::_impl::make_function_invoke_proxy<Function>(typename function_traits::argument_types{}, std::make_index_sequence<function_traits::argument_types::size>{}));

	return type_info_extender::add_function_info(std::move(function_info));
}

template<typename T>
template<typename ...Args, typename, typename>
info::function_info* native_type_info_extender<T>::add_constructor_info(std::string_view t_name)
{
	using arguments_type_list = traits::type_list<Args...>;

	if (get_info() == nullptr)
	{
		return nullptr;
	}

	auto function_info = std::make_unique<info::function_info>(query_type<T>());
	function_info->set_name(t_name);
	// Constructors are static functions.
	function_info->set_traits(info::function_trait::is_static);
	function_info->set_return_type(query_cvr_type<T>());
	detail_rtti::_impl::init_formal_arguments_info(*function_info, arguments_type_list{});
	function_info->set_invoke_proxy(make_constructor_proxy(arguments_type_list{}, std::make_index_sequence<arguments_type_list::size>{}));

	return type_info_extender::add_function_info(std::move(function_info));
}

}
