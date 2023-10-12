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

namespace km::rtti::extensions
{
template<typename T>
class native_type_info_extender;
template<auto Variable>
class native_variable_info_extender;
template<auto Function>
class native_function_info_extender;
}

namespace km::rtti
{

namespace detail_rtti
{

//! @brief Extender list node.
//! Extender nodes allow execution of custom code to extend existing info objects.
class KM_RTTI_API extender_node
{
public:
	using callback = void(*)();

public:
	extender_node(callback t_callback);
	extender_node(extender_node const&) = delete;
	extender_node(extender_node&&) = delete;
	~extender_node();

	void execute() const;

	extender_node const* get_next() const { return m_next; }

	extender_node& operator=(extender_node const&) = delete;
	extender_node& operator=(extender_node&&) = delete;

protected:
	void add_to_node_list(extender_node*& t_node_list);
	void remove_from_node_list(extender_node*& t_node_list);

private:
	callback m_callback;
	extender_node* m_next;
	extender_node* m_previous;
};

//! @brief Extender node for a C++ type.
template<typename T>
class type_extender_node : public extender_node
{
public:
	type_extender_node(callback t_callback);
	type_extender_node(type_extender_node const&) = delete;
	type_extender_node(type_extender_node&&) = delete;
	~type_extender_node();

	type_extender_node& operator=(type_extender_node const&) = delete;
	type_extender_node& operator=(type_extender_node&&) = delete;
};

//! @brief Extender node for a C++ non-member variable.
template<auto Variable>
class variable_extender_node : public extender_node
{
	static_assert(traits::is_object_pointer_v<std::remove_reference_t<decltype(Variable)>>, "Variable must be a pointer to non-member variable.");

public:
	variable_extender_node(callback t_callback);
	variable_extender_node(variable_extender_node const&) = delete;
	variable_extender_node(variable_extender_node&&) = delete;
	~variable_extender_node();

	variable_extender_node& operator=(variable_extender_node const&) = delete;
	variable_extender_node& operator=(variable_extender_node&&) = delete;
};

//! @brief Extender node for a C++ non-member function.
template<auto Function>
class function_extender_node : public extender_node
{
	static_assert(traits::is_function_pointer_v<std::remove_reference_t<decltype(Function)>>, "Function must be a pointer to non-member function.");

public:
	function_extender_node(callback t_callback);
	function_extender_node(function_extender_node const&) = delete;
	function_extender_node(function_extender_node&&) = delete;
	~function_extender_node();

	function_extender_node& operator=(function_extender_node const&) = delete;
	function_extender_node& operator=(function_extender_node&&) = delete;
};

//! @brief Namespace class that provides implementation details for the templated query functions as well as native info objects management.
class _impl
{
	friend class rtti::system;

	// native_type_info_extender needs access to get_type_info().
	template<typename T>
	friend class extensions::native_type_info_extender;

	// native_variable_info_extender needs access to get_variable_info().
	template<auto Variable>
	friend class extensions::native_variable_info_extender;

	// native_function_info_extender needs access to get_function_info().
	template<auto Function>
	friend class extensions::native_function_info_extender;

	// type_extender_node needs access to type_node.
	template<typename T>
	friend class type_extender_node;

	// variable_extender_node needs access to variable_node.
	template<auto Variable>
	friend class variable_extender_node;

	// function_extender_node needs access to function_node.
	template<auto Function>
	friend class function_extender_node;

public:
	template<typename T>
	static type get_type();

	template<auto Variable, typename = std::enable_if_t<traits::is_object_pointer_v<std::remove_reference_t<decltype(Variable)>>>>
	static variable get_variable();

	template<auto Function, typename = std::enable_if_t<traits::is_function_pointer_v<std::remove_reference_t<decltype(Function)>>>>
	static function get_function();

private:
	template<typename T>
	static info::type_info* get_type_info();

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

	template<typename ...Types>
	static auto type_list_to_cvr_type_array(traits::type_list<Types...>);

	//! @brief Implementation of a static node for a specific native C++ type.
	template<typename T>
	class type_node final : basic_node
	{
		friend class type_extender_node<T>;

	public:
		static info::type_info* get_type_info();

	protected:
		// basic_node
		virtual void create_info(std::unique_ptr<info::basic_info>&) override;
		// ~basic_node

	private:
		type_node() : basic_node() {}

		static std::string_view get_name();

	private:
		//! @brief Unused static variable whose only purpose is to enforce initialization of the type_node object during
		//! static initialization, which otherwise wouldn't happen until the very first call of type_node<T>::get_type_info().
		//! This ensures that all the statically registered types are available immediately upon system startup without the
		//! need to wait for the first query_type<T>() call.
		KM_USED inline static char m_init = (get_type_info(), 0);

		//! @brief List of extenders for this native node.
		inline static extender_node* m_extenders_list = nullptr;
	};

	//! Custom type info object for native enumerations.
	//! We don't use SFINAE here since it's private API.
	template<typename T>
	class native_enumeration_type_info : public info::type_info
	{
		static_assert(std::is_enum_v<T>, "km::rtti::detail_rtti::_impl::native_enumeration_type_info requires T to be an enum type.");

	public:
		using enumerator_info = std::tuple<T, std::string_view>;

	public:
		native_enumeration_type_info();

		bool add_enumerators(span<enumerator_info const> t_enumerators);

	private:
		static bool enumerator_properties(info::type_info const&, void* t_out, operations::enum_property t_property, std::size_t t_index);

	private:
		std::vector<enumerator_info> m_enumerators_info;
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

		friend class variable_extender_node<Variable>;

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

		//! @brief List of extenders for this native node.
		inline static extender_node* m_extenders_list = nullptr;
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

		friend class function_extender_node<Function>;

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

		//! @brief List of extenders for this native node.
		inline static extender_node* m_extenders_list = nullptr;
	};

	template<typename ...Types>
	static void init_formal_arguments_info(info::function_info&, traits::type_list<Types...>);

	template<auto Function, typename ...Args, std::size_t ...Indices>
	static operations::function_invoke make_function_invoke_proxy(traits::type_list<Args...>, std::index_sequence<Indices...>);
};

template<typename T>
type_extender_node<T>::type_extender_node(callback t_callback) :
	extender_node{ t_callback }
{
	// Add this to the static list.
	add_to_node_list(_impl::type_node<T>::m_extenders_list);

	// Execute the extender immediately if the type_info has been already initialized.
	if (_impl::type_node<T>::get_type_info())
	{
		execute();
	}
}

template<typename T>
type_extender_node<T>::~type_extender_node()
{
	remove_from_node_list(_impl::type_node<T>::m_extenders_list);
}

template<auto Variable>
variable_extender_node<Variable>::variable_extender_node(callback t_callback) :
	extender_node{ t_callback }
{
	// Add this to the static list.
	add_to_node_list(_impl::variable_node<Variable>::m_extenders_list);

	// Execute the extender immediately if the variable_info has been already initialized.
	if (_impl::variable_node<Variable>::get_variable_info())
	{
		execute();
	}
}

template<auto Variable>
variable_extender_node<Variable>::~variable_extender_node()
{
	remove_from_node_list(_impl::variable_node<Variable>::m_extenders_list);
}

template<auto Function>
function_extender_node<Function>::function_extender_node(callback t_callback) :
	extender_node{ t_callback }
{
	// Add this to the static list.
	add_to_node_list(_impl::function_node<Function>::m_extenders_list);

	// Execute the extender immediately if the function_info has been already initialized.
	if (_impl::function_node<Function>::get_function_info())
	{
		execute();
	}
}

template<auto Function>
function_extender_node<Function>::~function_extender_node()
{
	remove_from_node_list(_impl::function_node<Function>::m_extenders_list);
}

template<typename T>
type _impl::get_type()
{
	return { get_type_info<T>() };
}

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

template<typename T>
info::type_info* _impl::get_type_info()
{
	// Function types decay to function pointers, which would cause an infinite recursion when determing the pointee's type.
	using decay_type = std::conditional_t<std::is_function_v<T>, T, std::decay_t<T>>;
	return type_node<decay_type>::get_type_info();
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

template<typename ...Types>
auto _impl::type_list_to_cvr_type_array(traits::type_list<Types...>)
{
	return std::array<cvr_type, sizeof...(Types)>{ query_cvr_type<Types>()... };
}

template<typename T>
info::type_info* _impl::type_node<T>::get_type_info()
{
	// Using a static variables inside a function allows to "control" the initialization order of these objects,
	// thus handling initialization dependencies between type_info objects.
	static type_node<T> node;
	return static_cast<info::type_info*>(node.get_or_create_info());
}

template<typename T>
std::string_view _impl::type_node<T>::get_name()
{
#ifdef __FUNCTION__
	// This is the format of __FUNCTION__ (MSVC/VS 2019 implementation detail).
	// km::rtti::detail_rtti::_impl::type_node<{{type}}>::get_name
	constexpr std::size_t function_name_length = strlen(__FUNCTION__);
	constexpr std::size_t prefix_length = strlen("km::rtti::detail_rtti::_impl::type_node<");
	constexpr std::size_t suffix_length = strlen(">::get_name");
	constexpr std::size_t actual_length = function_name_length - prefix_length - suffix_length;
	return { __FUNCTION__ + prefix_length, actual_length };
#else
	// This is the format of __PRETTY_FUNCTION__ (as of Cygwin GCC 11.3)
	// static std::string_view km::rtti::detail_rtti::_impl::type_node<T>::get_name() [with T = {{type}}; std::string_view = std::basic_string_view<char>]
	constexpr std::size_t function_name_length = strlen(__PRETTY_FUNCTION__);
	constexpr std::size_t prefix_length = strlen("static std::string_view km::rtti::detail_rtti::_impl::type_node<T>::get_name() [with T = ");
	constexpr std::size_t suffix_length = strlen("; std::string_view = std::basic_string_view<char>]");
	constexpr std::size_t actual_length = function_name_length - prefix_length - suffix_length;
	return { __PRETTY_FUNCTION__ + prefix_length, actual_length };
#endif
}

template<typename T>
void _impl::type_node<T>::create_info(std::unique_ptr<info::basic_info>& t_info)
{
	if constexpr (std::is_void_v<T>)
	{
		t_info = std::make_unique<info::type_info>(info::type_category::void_type);
	}
	else if constexpr (std::is_arithmetic_v<T>)
	{
		t_info = std::make_unique<info::type_info>(info::type_category::arithmetic_type);
	}
	else if constexpr (std::is_pointer_v<T>)
	{
		t_info = std::make_unique<info::type_info>(info::type_category::pointer_type);
	}
	else if constexpr (std::is_enum_v<T>)
	{
		// Native enums use their own type_info implementation that stores the enumerators info.
		t_info = std::make_unique<native_enumeration_type_info<T>>();
	}
	else if constexpr (std::is_class_v<T>)
	{
		t_info = std::make_unique<info::type_info>(info::type_category::class_type);
	}
	else if constexpr (std::is_union_v<T>)
	{
		t_info = std::make_unique<info::type_info>(info::type_category::union_type);
	}
	else if constexpr (std::is_function_v<T>)
	{
		t_info = std::make_unique<info::type_info>(info::type_category::function_type);
	}
	else if constexpr (std::is_member_object_pointer_v<T>)
	{
		t_info = std::make_unique<info::type_info>(info::type_category::member_object_pointer_type);
	}
	else if constexpr (std::is_member_function_pointer_v<T>)
	{
		t_info = std::make_unique<info::type_info>(info::type_category::member_function_pointer_type);
	}
	else
	{
		static_assert(std::is_same_v<T, T>, "The type belongs to an unknown category. Cannot provide info for this type.");
	}
	auto const info = static_cast<info::type_info*>(t_info.get());

	info->set_name(get_name());

	if constexpr (!std::is_void_v<T>)
	{
		// Native abstract types can have virtual destructors, but they're useless for RTTI so we don't reflect them.
		// In addition, omitting the destructor makes them non-creatable in the RTTI API, which is intended.
		info->set_traits(
			(info::type_trait::default_constructible * std::is_default_constructible_v<T>) |
			(info::type_trait::copy_constructible * std::is_copy_constructible_v<T>) |
			(info::type_trait::move_constructible * std::is_move_constructible_v<T>) |
			(info::type_trait::destructible * std::is_destructible_v<T> * !std::is_abstract_v<T>) |
			(info::type_trait::copy_assignable * std::is_copy_assignable_v<T>) |
			(info::type_trait::move_assignable * std::is_move_assignable_v<T>));

		if constexpr (!std::is_function_v<T>)
		{
			info->set_size(sizeof(T));
			info->set_alignment(alignof(T));
		}

		if constexpr (traits::has_member_operator_new_v<T, std::align_val_t>)
		{
			info->set_allocator(
				[](info::type_info const&, std::size_t t_size, std::size_t t_alignment) -> void*
				{
					return T::operator new(t_size, std::align_val_t{ t_alignment });
				});
		}
		else if constexpr (traits::has_member_operator_new_v<T>)
		{
			// The class-specific allocator function has higher precedence than the alignment-aware global allocator function,
			// even if there's no version accepting std::align_val_t. The reason is that the class-specific allocator is
			// considered more "knowledgeable" about the type than the alignment-aware global allocator. This matches the
			// resolution rules for operator new, and it basically means we're still providing the custom allocator function.
			info->set_allocator(
				[](info::type_info const&, std::size_t t_size, std::size_t /*t_alignment*/) -> void*
				{
					return T::operator new(t_size);
				});
		}

		if constexpr (traits::has_member_operator_delete_v<T, std::align_val_t>)
		{
			info->set_deallocator(
				[](info::type_info const&, void* t_memory, std::size_t t_alignment) -> void*
				{
					return T::operator delete(t_memory, std::align_val_t{ t_alignment });
				});
		}
		else if constexpr (traits::has_member_operator_delete_v<T>)
		{
			// See the comment about the alignment-unaware class-specific allocator.
			info->set_deallocator(
				[](info::type_info const&, void* t_memory, std::size_t /*t_alignment*/)
				{
					return T::operator delete(t_memory);
				});
		}
		else if constexpr (traits::has_member_operator_delete_v<T, std::size_t, std::align_val_t>)
		{
			// The size-aware deallocator function has less precedence over the size-unaware one if both are defined, matching the resolution rules for operator delete.
			info->set_deallocator(
				[](info::type_info const&, void* t_memory, std::size_t t_alignment) -> void*
				{
					return T::operator delete(t_memory, sizeof(T), std::align_val_t{ t_alignment });
				});
		}
		else if constexpr (traits::has_member_operator_delete_v<T, std::size_t>)
		{
			info->set_deallocator(
				[](info::type_info const&, void* t_memory, std::size_t /*t_alignment*/)
				{
					return T::operator delete(t_memory, sizeof(T));
				});
		}

		if constexpr (std::is_default_constructible_v<T> && !std::is_trivially_default_constructible_v<T>)
		{
			// Perform non-allocating construction.
			info->set_default_constructor(
				[](info::type_info const&, void* t_pAddress, bool t_valueInitialize)
				{
					t_valueInitialize ? ::new (t_pAddress) T{} : ::new (t_pAddress) T;
				});
		}

		if constexpr (std::is_copy_constructible_v<T> && !std::is_trivially_copy_constructible_v<T>)
		{
			// Perform non-allocating construction.
			info->set_copy_constructor(
				[](info::type_info const&, void* t_pAddress, void const* t_other)
				{
					::new (t_pAddress) T(*static_cast<T const*>(t_other));
				});
		}

		if constexpr (std::is_move_constructible_v<T> && !std::is_trivially_move_constructible_v<T>)
		{
			// Perform non-allocating construction.
			info->set_move_constructor(
				[](info::type_info const&, void* t_pAddress, void* t_other)
				{
					::new (t_pAddress) T(std::move(*static_cast<T*>(t_other)));
				});
		}

		if constexpr (std::is_destructible_v<T> && !std::is_trivially_destructible_v<T> && !std::is_abstract_v<T>)
		{
			// Perform non-allocating destruction.
			// The destructor is omitted for abstract types.
			info->set_destructor(
				[](info::type_info const&, void* t_object)
				{
					static_cast<T*>(t_object)->~T();
				});
		}

		if constexpr (std::is_copy_assignable_v<T> && !std::is_trivially_copy_assignable_v<T>)
		{
			info->set_copy_assignment_operator(
				[](info::type_info const&, void* t_object, void const* t_other)
				{
					*static_cast<T*>(t_object) = *static_cast<T const*>(t_other);
				});
		}

		if constexpr (std::is_move_assignable_v<T> && !std::is_trivially_move_assignable_v<T>)
		{
			info->set_move_assignment_operator(
				[](info::type_info const&, void* t_object, void* t_other)
				{
					*static_cast<T*>(t_object) = std::move(*static_cast<T*>(t_other));
				});
		}

		// Category-specific properties.
		if constexpr (std::is_pointer_v<T>)
		{
			info->set_pointee_type(query_cvr_type<std::remove_pointer_t<T>>());
			// Only pointers to variable (except void*) are dereferenceable.
			if constexpr (std::conjunction_v<traits::is_object_pointer<T>, std::negation<std::is_void<std::remove_pointer_t<T>>>>)
			{
				info->set_dereference_operator(
					[](info::type_info const&, void const* t_pointer, void const volatile* t_volatile_pointer) -> void const volatile*
					{
						return t_pointer ? *static_cast<T const*>(t_pointer) : *static_cast<T const volatile*>(t_volatile_pointer);
					});
			}
		}
		else if constexpr (std::is_enum_v<T>)
		{
			info->set_underlying_type(query_type<std::underlying_type_t<T>>());
		}
		else if constexpr (std::is_function_v<T>)
		{
			using function_traits = traits::function_traits<std::decay_t<T>>;
			info->set_return_type(query_cvr_type<typename function_traits::return_type>());
			info->set_argument_types(to_span(type_list_to_cvr_type_array(typename function_traits::argument_types{})));
		}
	}

	// Go through the extenders list and execute each extender function.
	for (extender_node const* node = m_extenders_list; node != nullptr; node = node->get_next())
	{
		node->execute();
	}
}

template<typename T>
_impl::native_enumeration_type_info<T>::native_enumeration_type_info() :
	type_info{ info::type_category::enumeration_type },
	m_enumerators_info{}
{
	set_enumerator_properties_function(&enumerator_properties);
}

template<typename T>
bool _impl::native_enumeration_type_info<T>::add_enumerators(span<enumerator_info const> t_enumerators)
{
	m_enumerators_info.reserve(m_enumerators_info.size() + t_enumerators.get_size());
	for (enumerator_info const& enumerator : t_enumerators)
	{
		m_enumerators_info.push_back(enumerator);
	}
	return true;
}

template<typename T>
bool _impl::native_enumeration_type_info<T>::enumerator_properties(info::type_info const& t_info, void* t_out, operations::enum_property t_property, std::size_t t_index)
{
	auto const& enum_info = static_cast<detail_rtti::_impl::native_enumeration_type_info<T> const&>(t_info);
	switch (t_property)
	{
	case operations::enum_property::count:
		*static_cast<std::size_t*>(t_out) = enum_info.m_enumerators_info.size();
		return true;

	case operations::enum_property::value:
		if (t_index >= enum_info.m_enumerators_info.size())
		{
			return false;
		}
		*static_cast<T*>(t_out) = std::get<0>(enum_info.m_enumerators_info[t_index]);
		return true;

	case operations::enum_property::name:
		if (t_index >= enum_info.m_enumerators_info.size())
		{
			return false;
		}
		*static_cast<std::string_view*>(t_out) = std::get<1>(enum_info.m_enumerators_info[t_index]);
		return true;

	default:
		return false;
	}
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

	// Go through the extenders list and execute each extender function.
	for (extender_node const* node = m_extenders_list; node != nullptr; node = node->get_next())
	{
		node->execute();
	}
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

	// Go through the extenders list and execute each extender function.
	for (extender_node const* node = m_extenders_list; node != nullptr; node = node->get_next())
	{
		node->execute();
	}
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
	return detail_rtti::_impl::get_type<T>();
}

template<typename T>
cvr_type query_cvr_type()
{
	return cvr_type{ query_type<T>(), std::is_const_v<std::remove_reference_t<T>>, std::is_volatile_v<std::remove_reference_t<T>>, std::is_reference_v<T>, std::is_rvalue_reference_v<T> };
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
