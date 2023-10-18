//!
//! @file   km/rtti/_cpp/types.inl
//! @author KanjiMachine
//! @brief  RTTI implementation details - C++ types.
//!

#pragma once

#include "types.h"

// C++
#include <array>

// km.common
#include <km/traits.h>

#include "../info/type_info.h"
#include "../system.h"

namespace km::rtti
{

template<typename T>
type _cpp_type::get()
{
	// Function types decay to function pointers, which would cause an infinite recursion when determing the pointee's type.
	using decay_type = std::conditional_t<std::is_function_v<T>, T, std::decay_t<T>>;
	return { get_info<decay_type>() };
}

template<typename T>
info::type_info* _cpp_type::get_info()
{
	static node<T> info_node;
	return info_node.lazy_get();
}

template<typename ...Types>
auto _cpp_type::type_list_to_cvr_type_array(traits::type_list<Types...>)
{
	return std::array<cvr_type, sizeof...(Types)>{ query_cvr_type<Types>()... };
}

inline _cpp_type::basic_node::basic_node(type_id t_id, info::type_category t_category, init_function t_init_function) :
	m_info{},
	m_id{ t_id },
	m_category{ t_category },
	m_init_function{ t_init_function }
{
}

inline _cpp_type::basic_node::~basic_node()
{
	if (m_info)
	{
		fini();
	}
}

inline info::type_info* _cpp_type::basic_node::lazy_get()
{
	if (m_info == nullptr)
	{
		init();
	}
	return m_info;
}

template<typename T>
_cpp_type::node<T>::node() :
	basic_node{ type_id::of<T>(), get_category(), &node::init_info }
{
}

template<typename T>
info::type_category _cpp_type::node<T>::get_category()
{
	if constexpr (std::is_void_v<T>)
	{
		return info::type_category::void_type;
	}
	else if constexpr (std::is_arithmetic_v<T>)
	{
		return info::type_category::arithmetic_type;
	}
	else if constexpr (std::is_pointer_v<T>)
	{
		return info::type_category::pointer_type;
	}
	else if constexpr (std::is_enum_v<T>)
	{
		return info::type_category::enumeration_type;
	}
	else if constexpr (std::is_class_v<T>)
	{
		return info::type_category::class_type;
	}
	else if constexpr (std::is_union_v<T>)
	{
		return info::type_category::union_type;
	}
	else if constexpr (std::is_function_v<T>)
	{
		return info::type_category::function_type;
	}
	else if constexpr (std::is_member_object_pointer_v<T>)
	{
		return info::type_category::member_object_pointer_type;
	}
	else if constexpr (std::is_member_function_pointer_v<T>)
	{
		return info::type_category::member_function_pointer_type;
	}
	else
	{
		static_assert(traits::static_error_v<T>, "km::rtti::_cpp_type::node<T>::get_category(): The type T belongs to an unknown category.");
	}
}

template<typename T>
void _cpp_type::node<T>::init_info(info::type_info& t_info)
{
	t_info.set_name(type_id::of<T>().to_string());

	if constexpr (!std::is_void_v<T>)
	{
		// Native abstract types can have virtual destructors, but they're useless for RTTI so we don't reflect them.
		// In addition, omitting the destructor makes them non-creatable in the RTTI API, which is intended.
		t_info.set_traits(
			(info::type_trait::default_constructible * std::is_default_constructible_v<T>) |
			(info::type_trait::copy_constructible * std::is_copy_constructible_v<T>) |
			(info::type_trait::move_constructible * std::is_move_constructible_v<T>) |
			(info::type_trait::destructible * std::is_destructible_v<T> *!std::is_abstract_v<T>) |
			(info::type_trait::copy_assignable * std::is_copy_assignable_v<T>) |
			(info::type_trait::move_assignable * std::is_move_assignable_v<T>));

		if constexpr (!std::is_function_v<T>)
		{
			t_info.set_size(sizeof(T));
			t_info.set_alignment(alignof(T));
		}

		// Custom allocators and deallocators are useless if the type is not destructible, since they will never be used.
		if constexpr (std::is_destructible_v<T>)
		{
			if constexpr (traits::has_member_operator_new_v<T, std::align_val_t>)
			{
				t_info.set_allocator(
					[](info::type_info const&, std::size_t t_size, std::size_t t_alignment) -> void*
					{
						return T::operator new(t_size, std::align_val_t{ t_alignment });
					}
				);
			}
			else if constexpr (traits::has_member_operator_new_v<T>)
			{
				// The class-specific allocator function has higher precedence than the alignment-aware global allocator function,
				// even if there's no version accepting std::align_val_t. The reason is that the class-specific allocator is
				// considered more "knowledgeable" about the type than the alignment-aware global allocator. This matches the
				// resolution rules for operator new, and it basically means we're still providing the custom allocator function.
				t_info.set_allocator(
					[](info::type_info const&, std::size_t t_size, std::size_t /*t_alignment*/) -> void*
					{
						return T::operator new(t_size);
					}
				);
			}

			if constexpr (traits::has_member_operator_delete_v<T, std::align_val_t>)
			{
				t_info.set_deallocator(
					[](info::type_info const&, void* t_data, std::size_t /*t_size*/, std::size_t t_alignment) -> void*
					{
						return T::operator delete(t_data, std::align_val_t{ t_alignment });
					}
				);
			}
			else if constexpr (traits::has_member_operator_delete_v<T>)
			{
				// See the comment about the alignment-unaware class-specific allocator.
				t_info.set_deallocator(
					[](info::type_info const&, void* t_data, std::size_t /*t_size*/, std::size_t /*t_alignment*/)
					{
						return T::operator delete(t_data);
					}
				);
			}
			else if constexpr (traits::has_member_operator_delete_v<T, std::size_t, std::align_val_t>)
			{
				// The size-aware deallocator function has less precedence over the size-unaware one if both are defined, matching the resolution rules for operator delete.
				t_info.set_deallocator(
					[](info::type_info const&, void* t_data, std::size_t t_size, std::size_t t_alignment) -> void*
					{
						return T::operator delete(t_data, t_size, std::align_val_t{ t_alignment });
					}
				);
			}
			else if constexpr (traits::has_member_operator_delete_v<T, std::size_t>)
			{
				t_info.set_deallocator(
					[](info::type_info const&, void* t_data, std::size_t t_size, std::size_t /*t_alignment*/)
					{
						return T::operator delete(t_data, t_size);
					}
				);
			}
		}

		if constexpr (std::is_default_constructible_v<T> && !std::is_trivially_default_constructible_v<T>)
		{
			// Perform non-allocating construction.
			t_info.set_default_constructor(
				[](info::type_info const&, void* t_pAddress, bool t_valueInitialize)
				{
					t_valueInitialize ? ::new (t_pAddress) T{} : ::new (t_pAddress) T;
				}
			);
		}

		if constexpr (std::is_copy_constructible_v<T> && !std::is_trivially_copy_constructible_v<T>)
		{
			// Perform non-allocating construction.
			t_info.set_copy_constructor(
				[](info::type_info const&, void* t_pAddress, void const* t_other)
				{
					::new (t_pAddress) T(*static_cast<T const*>(t_other));
				}
			);
		}

		if constexpr (std::is_move_constructible_v<T> && !std::is_trivially_move_constructible_v<T>)
		{
			// Perform non-allocating construction.
			t_info.set_move_constructor(
				[](info::type_info const&, void* t_pAddress, void* t_other)
				{
					::new (t_pAddress) T(std::move(*static_cast<T*>(t_other)));
				}
			);
		}

		if constexpr (std::is_destructible_v<T> && !std::is_trivially_destructible_v<T> && !std::is_abstract_v<T>)
		{
			// Perform non-allocating destruction.
			// The destructor is omitted for abstract types.
			t_info.set_destructor(
				[](info::type_info const&, void* t_object)
				{
					static_cast<T*>(t_object)->~T();
				}
			);
		}

		if constexpr (std::is_copy_assignable_v<T> && !std::is_trivially_copy_assignable_v<T>)
		{
			t_info.set_copy_assignment_operator(
				[](info::type_info const&, void* t_object, void const* t_other)
				{
					*static_cast<T*>(t_object) = *static_cast<T const*>(t_other);
				}
			);
		}

		if constexpr (std::is_move_assignable_v<T> && !std::is_trivially_move_assignable_v<T>)
		{
			t_info.set_move_assignment_operator(
				[](info::type_info const&, void* t_object, void* t_other)
				{
					*static_cast<T*>(t_object) = std::move(*static_cast<T*>(t_other));
				}
			);
		}

		// Category-specific properties.
		if constexpr (std::is_pointer_v<T>)
		{
			t_info.set_pointee_type(query_cvr_type<std::remove_pointer_t<T>>());
			// Only pointers to variable (except void*) are dereferenceable.
			if constexpr (std::conjunction_v<traits::is_object_pointer<T>, std::negation<std::is_void<std::remove_pointer_t<T>>>>)
			{
				t_info.set_dereference_operator(
					[](info::type_info const&, void const* t_pointer, void const volatile* t_volatile_pointer) -> void const volatile*
					{
						return t_pointer ? *static_cast<T const*>(t_pointer) : *static_cast<T const volatile*>(t_volatile_pointer);
					}
				);
			}
		}
		else if constexpr (std::is_enum_v<T>)
		{
			t_info.set_underlying_type(query_type<std::underlying_type_t<T>>());
			// The enumerator properties function is setup separately.
		}
		else if constexpr (std::is_function_v<T>)
		{
			using function_traits = traits::function_traits<std::decay_t<T>>;
			t_info.set_return_type(query_cvr_type<typename function_traits::return_type>());
			t_info.set_argument_types(to_span(type_list_to_cvr_type_array(typename function_traits::argument_types{})));
		}
	}
}

}
