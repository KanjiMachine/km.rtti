//!
//! @file   km/rtti/system.inl
//! @author KanjiMachine
//! @brief  RTTI system and global registry API.
//!

#pragma once

#include "system.h"

// C++
#include <array>
#include <memory>
#include <new>
#include <string_view>
#include <tuple>
#include <type_traits>
#include <vector>

// km.common
#include <km/constexpr_utils.h>
#include <km/macro_utils.h>
#include <km/span_utils.h>
#include <km/traits.h>

#include "info/basic_info.h"
#include "info/formal_argument_info.h"
#include "info/function_info.h"
#include "info/type_info.h"
#include "info/variable_info.h"
#include "type.h"
#include "_cpp/types.h"

namespace km::rtti::extensions
{
template<typename T>
class cpp_type_info_extender;
template<auto Variable>
class cpp_variable_info_extender;
template<auto Function>
class cpp_function_info_extender;
}

namespace km::rtti::_cpp
{
template<typename T>
type get_type();
}

namespace km::rtti
{

namespace detail_rtti
{

//! @brief Namespace class that provides implementation details for the templated query functions as well as native info objects management.
class _impl
{
	friend class rtti::system;

	// cpp_type_info_extender needs access to get_type_info().
	template<typename T>
	friend class extensions::cpp_type_info_extender;

	// cpp_variable_info_extender needs access to get_variable_info().
	template<auto Variable>
	friend class extensions::cpp_variable_info_extender;

	// cpp_function_info_extender needs access to get_function_info().
	template<auto Function>
	friend class extensions::cpp_function_info_extender;

public:
	template<auto Variable, typename = std::enable_if_t<traits::is_object_pointer_v<std::remove_reference_t<decltype(Variable)>>>>
	static variable get_variable();

	template<auto Function, typename = std::enable_if_t<traits::is_function_pointer_v<std::remove_reference_t<decltype(Function)>>>>
	static function get_function();

private:
	template<auto Variable>
	static info::variable_info* get_variable_info();

	template<auto Function>
	static info::function_info* get_function_info();

	//! @brief Node object that is part of a (static) list built during static initialization.
	//! It provides a way for the system to know all the info being registered statically,
	//! so that their info object can be created and initialized upon system startup.
	class KM_RTTI_API basic_node
	{
		friend class rtti::system;

	public:
		basic_node();
		basic_node(basic_node const&) = delete;
		basic_node(basic_node&&) = delete;
		virtual ~basic_node();

		basic_node& operator=(basic_node const&) = delete;
		basic_node& operator=(basic_node&&) = delete;

		info::basic_info* get_or_create_info();

	protected:
		virtual void create_info(std::unique_ptr<info::basic_info>& t_info) = 0;

	private:
		void delete_info();

	private:
		static basic_node* m_nodes_list;

	private:
		std::unique_ptr<info::basic_info> m_info;
		basic_node* m_next;
		basic_node* m_previous;
	};

	//! @brief Implementation of a static node for a specific native C++ global variable.
	//! Not using SFINAE for private APIs makes the string returned by get_name() a bit shorter.
	template<auto Variable>
	class variable_node : basic_node
	{
		//! If Variable is a pointer to non-const variable then decltype(Variable) yields a pointer type (which is expected),
		//! but if Variable is a pointer to const variable then decltype(Variable) yields a reference to pointer type when compiling with MSVC;
		//! I think this is a bug in the MSVC compiler; however using std::remove_reference_t<> works as an easy workaround.
		using pointer = std::remove_reference_t<decltype(Variable)>;
		static_assert(traits::is_object_pointer_v<pointer>, "Variable must be a pointer to non-member variable.");

	public:
		static info::variable_info* get_variable_info();

	protected:
		// basic_node
		virtual void create_info(std::unique_ptr<info::basic_info>&) override;
		// ~basic_node

	private:
		variable_node() : basic_node() {}

		static std::string_view get_name();

	private:
		//! @see type_node::m_init.
		KM_USED inline static char m_init = (get_variable_info(), 0);
	};

	template<auto Variable>
	static void const volatile* variable_access_proxy(info::variable_info const&, void const volatile* t_object);

	//! @brief Implementation of a static node for a specific native C++ global function.
	//! Not using SFINAE for private APIs makes the string returned by get_name() a bit shorter.
	template<auto Function>
	class function_node : basic_node
	{
		//! See variable_node for the reason why we use std::remove_reference_t<> here.
		using pointer = std::remove_reference_t<decltype(Function)>;
		static_assert(traits::is_function_pointer_v<pointer>, "Function must be a pointer to non-member function.");

	public:
		static info::function_info* get_function_info();

	protected:
		// basic_node
		virtual void create_info(std::unique_ptr<info::basic_info>&) override;
		// ~basic_node

	private:
		function_node() : basic_node() {}

		static std::string_view get_name();

	private:
		//! @see type_node::m_init.
		KM_USED inline static char m_init = (get_function_info(), 0);
	};

	template<typename ...Types>
	static void init_formal_arguments_info(info::function_info&, traits::type_list<Types...>);

	template<auto Function, typename ...Args, std::size_t ...Indices>
	static operations::function_invoke make_function_invoke_proxy(traits::type_list<Args...>, std::index_sequence<Indices...>);
};

template<auto Variable, typename>
variable _impl::get_variable()
{
	return { get_variable_info<Variable>() };
}

template<auto Function, typename>
function _impl::get_function()
{
	return { get_function_info<Function>() };
}

template<auto Variable>
info::variable_info* _impl::get_variable_info()
{
	return variable_node<Variable>::get_variable_info();
}

template<auto Function>
info::function_info* _impl::get_function_info()
{
	return function_node<Function>::get_function_info();
}

template<auto Variable>
info::variable_info* _impl::variable_node<Variable>::get_variable_info()
{
	static variable_node<Variable> node;
	return static_cast<info::variable_info*>(node.get_or_create_info());
}

template<auto Variable>
std::string_view _impl::variable_node<Variable>::get_name()
{
#ifdef __FUNCTION__
	// This is the format of __FUNCTION__ (MSVC/VS 2019 implementation detail).
	// km::rtti::detail_rtti::_impl::variable_node<&{{variable}}>::get_name
	constexpr std::size_t function_name_length = strlen(__FUNCTION__);
	constexpr std::size_t prefix_length = strlen("km::rtti::detail_rtti::_impl::variable_node<&");
	constexpr std::size_t suffix_length = strlen(">::get_name");
	constexpr std::size_t actual_length = function_name_length - prefix_length - suffix_length;
	return { __FUNCTION__ + prefix_length, actual_length };
#else
	// This is the format of __PRETTY_FUNCTION__  (Cygwin GCC 11.3 implementation detail).
	// static std::string_view km::rtti::detail_rtti::_impl::variable_node<Variable>::get_name() [with auto Variable = (& {{variable}}); std::string_view = std::basic_string_view<char>]
	constexpr std::size_t function_name_length = strlen(__PRETTY_FUNCTION__);
	constexpr std::size_t prefix_length = strlen("static std::string_view km::rtti::detail_rtti::_impl::variable_node<Variable>::get_name() [with auto Variable = (& ");
	constexpr std::size_t suffix_length = strlen("); std::string_view = std::basic_string_view<char>]");
	constexpr std::size_t actual_length = function_name_length - prefix_length - suffix_length;
	return { __PRETTY_FUNCTION__ + prefix_length, actual_length };
#endif
}

template<auto Variable>
void _impl::variable_node<Variable>::create_info(std::unique_ptr<info::basic_info>& t_info)
{
	t_info = std::make_unique<info::variable_info>();
	auto const info = static_cast<info::variable_info*>(t_info.get());

	info->set_name(get_name());
	info->set_type(query_cvr_type<std::remove_pointer_t<pointer>>());
	// There's a bug in the MSVC compiler that prevents us from using a lambda here.
	// When using a lamdba the template paramter Variable "loses" the pointer type, although decltype(Variable) still gives a (potentially reference to) pointer type.
	info->set_access_proxy(&variable_access_proxy<Variable>);
}

template<auto Variable>
void const volatile* _impl::variable_access_proxy(info::variable_info const&, void const volatile* /*t_object*/)
{
	return Variable;
}

template<auto Function>
info::function_info* _impl::function_node<Function>::get_function_info()
{
	static function_node<Function> node;
	return static_cast<info::function_info*>(node.get_or_create_info());
}

template<auto Function>
std::string_view _impl::function_node<Function>::get_name()
{
#ifdef __FUNCTION__
	// This is the format of __FUNCTION__ (MSVC/VS 2019 implementation detail).
	// km::rtti::detail_rtti::_impl::function_node<&{{variable}}>::get_name
	constexpr std::size_t function_name_length = strlen(__FUNCTION__);
	constexpr std::size_t prefix_length = strlen("km::rtti::detail_rtti::_impl::function_node<&");
	constexpr std::size_t suffix_length = strlen(">::get_name");
	constexpr std::size_t actual_length = function_name_length - prefix_length - suffix_length;
	return { __FUNCTION__ + prefix_length, actual_length };
#else
	// This is the format of __PRETTY_FUNCTION__ (Cygwin GCC 11.3 implementation detail).
	// static std::string_view km::rtti::detail_rtti::_impl::function_node<Function>::get_name() [with auto Function = {{function}}; std::string_view = std::basic_string_view<char>]
	constexpr std::size_t function_name_length = strlen(__PRETTY_FUNCTION__);
	constexpr std::size_t prefix_length = strlen("static std::string_view km::rtti::detail_rtti::_impl::function_node<Function>::get_name() [with auto Function = ");
	constexpr std::size_t suffix_length = strlen("; std::string_view = std::basic_string_view<char>]");
	constexpr std::size_t actual_length = function_name_length - prefix_length - suffix_length;
	return { __PRETTY_FUNCTION__ + prefix_length, actual_length };
#endif
}

template<auto Function>
void _impl::function_node<Function>::create_info(std::unique_ptr<info::basic_info>& t_info)
{
	t_info = std::make_unique<info::function_info>();
	auto const info = static_cast<info::function_info*>(t_info.get());

	using function_traits = traits::function_traits<pointer>;

	info->set_name(get_name());
	info->set_return_type(query_cvr_type<typename function_traits::return_type>());
	init_formal_arguments_info(*info, typename function_traits::argument_types{});
	info->set_invoke_proxy(make_function_invoke_proxy<Function>(typename function_traits::argument_types{}, std::make_index_sequence<function_traits::argument_types::size>{}));
}

template<typename ...Types>
void _impl::init_formal_arguments_info(info::function_info& t_info, traits::type_list<Types...>)
{
	constexpr std::size_t arguments_count = traits::type_list<Types...>::size;
	if constexpr (arguments_count > 0)
	{
		std::unique_ptr<info::formal_argument_info> arguments[arguments_count];
		for (std::size_t i = 0; i < arguments_count; ++i)
		{
			arguments[i] = std::make_unique<info::formal_argument_info>();
		}
		t_info.add_formal_argument(arguments);

		cvr_type const argument_types[] = { query_cvr_type<Types>()... };
		for (std::size_t i = 0; i < arguments_count; ++i)
		{
			info::formal_argument_info* const argument_info = t_info.get_formal_arguments()[i].data.get();
			argument_info->set_type(argument_types[i]);
		}
	}
}

template<auto Function, typename ...Args, std::size_t ...Indices>
operations::function_invoke _impl::make_function_invoke_proxy(traits::type_list<Args...>, std::index_sequence<Indices...>)
{
	using pointer = std::remove_reference_t<decltype(Function)>;
	static_assert(traits::is_function_pointer_v<pointer>, "Function must be a pointer to non-member function.");

	using function_traits = traits::function_traits<pointer>;
	using return_type = typename function_traits::return_type;
	static_assert(std::is_same_v<traits::type_list<Args...>, typename function_traits::argument_types>);

	return [](info::function_info const&, void* t_return_value, void* /*t_this*/, span<void* const> t_arguments) -> void const volatile*
	{
		if constexpr (std::is_void_v<return_type>)
		{
			// The function has no return value; return nullptr.
			Function(std::forward<Args>(*static_cast<std::remove_reference_t<Args>*>(t_arguments[Indices]))...);
			return nullptr;
		}
		else if constexpr (std::is_lvalue_reference_v<return_type>)
		{
			// Return a pointer to the referenced object.
			return &(Function(std::forward<Args>(*static_cast<std::remove_reference_t<Args>*>(t_arguments[Indices]))...));
		}
		else
		{
			// Perform in-place construction of the return value on t_return_value.
			return ::new (t_return_value) return_type(Function(std::forward<Args>(*static_cast<std::remove_reference_t<Args>*>(t_arguments[Indices]))...));
		}
	};
}

}

namespace global_registry
{

template<typename T>
type query_type()
{
	return _cpp::get_type<T>();
}

template<typename T>
cvr_type query_cvr_type()
{
	return cvr_type{
		_cpp::get_type<traits::remove_cvref_t<T>>(),
		std::is_const_v<std::remove_reference_t<T>>,
		std::is_volatile_v<std::remove_reference_t<T>>,
		std::is_reference_v<T>,
		std::is_rvalue_reference_v<T>
	};
}

template<auto Variable, typename>
variable query_variable()
{
	return detail_rtti::_impl::get_variable<Variable>();
}

template<auto Function, typename>
function query_function()
{
	return detail_rtti::_impl::get_function<Function>();
}

}

}
