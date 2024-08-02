//!
//! \file   km/rtti/_cpp/types.inl
//! \author KanjiMachine
//! \brief  RTTI implementation details - C++ types.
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
	using pure_type = traits::remove_cvref_t<T>;
	return { get_info<pure_type>() };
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
	else if constexpr (std::is_array_v<T>)
	{
		return info::type_category::array_type;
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
		// check_type is the type we use for traits test here, in order to determine what information to add.
		// - For non-array types, check_type is T itself.
		// - For bounded array types, check_type is the "true" element type, obtained by removing all the extents.
		// - For unbounded array types, check_type is void; unbounded array types are incomplete types.
		// Operations for array types are done differently than the native C++ way, which gives us support for stuff that otherwise wouldn't be allowed, like copy/move constructor/assignment.
		using check_type =
			std::conditional_t<
				std::is_array_v<T>,
				std::conditional_t<
					traits::is_bounded_array_v<T>,
					std::remove_all_extents_t<T>,
					void
				>,
				T
			>;
		bool constexpr is_default_constructible = std::is_default_constructible_v<check_type>;
		bool constexpr is_copy_constructible = std::is_copy_constructible_v<check_type>;
		bool constexpr is_move_constructible = std::is_move_constructible_v<check_type>;
		bool constexpr is_destructible = std::is_destructible_v<check_type> && !std::is_abstract_v<check_type>;
		bool constexpr is_copy_assignable = std::is_copy_assignable_v<check_type>;
		bool constexpr is_move_assignable = std::is_move_assignable_v<check_type>;
		bool constexpr is_nontrivially_default_constructible = is_default_constructible && !std::is_trivially_default_constructible_v<check_type>;
		bool constexpr is_nontrivially_copy_constructible = is_copy_constructible && !std::is_trivially_copy_constructible_v<check_type>;
		bool constexpr is_nontrivially_move_constructible = is_move_constructible && !std::is_trivially_move_constructible_v<check_type>;
		bool constexpr is_nontrivially_destructible = is_destructible && !std::is_trivially_destructible_v<check_type>;
		bool constexpr is_nontrivially_copy_assignable = is_copy_assignable && !std::is_trivially_copy_assignable_v<check_type>;
		bool constexpr is_nontrivially_move_assignable = is_move_assignable && !std::is_trivially_move_assignable_v<check_type>;

		t_info.set_traits(
			(info::type_trait::default_constructible * is_default_constructible) |
			(info::type_trait::copy_constructible * is_copy_constructible) |
			(info::type_trait::move_constructible * is_move_constructible) |
			(info::type_trait::destructible * is_destructible) |
			(info::type_trait::copy_assignable * is_copy_assignable) |
			(info::type_trait::move_assignable * is_move_assignable));

		if constexpr (!std::is_function_v<T>)
		{
			if constexpr (!traits::is_unbounded_array_v<T>)
			{
				t_info.set_size(sizeof(T));
			}
			t_info.set_alignment(alignof(T));
		}

		// Custom allocators and deallocators are useless if the type is not destructible, since they will never be used.
		if constexpr (is_destructible)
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
					[](info::type_info const&, void* t_data, std::size_t /*t_size*/, std::size_t t_alignment) noexcept
					{
						T::operator delete(t_data, std::align_val_t{ t_alignment });
					}
				);
			}
			else if constexpr (traits::has_member_operator_delete_v<T>)
			{
				// See the comment about the alignment-unaware class-specific allocator.
				t_info.set_deallocator(
					[](info::type_info const&, void* t_data, std::size_t /*t_size*/, std::size_t /*t_alignment*/) noexcept
					{
						T::operator delete(t_data);
					}
				);
			}
			else if constexpr (traits::has_member_operator_delete_v<T, std::size_t, std::align_val_t>)
			{
				// The size-aware deallocator function has less precedence over the size-unaware one if both are defined, matching the resolution rules for operator delete.
				t_info.set_deallocator(
					[](info::type_info const&, void* t_data, std::size_t t_size, std::size_t t_alignment) noexcept
					{
						T::operator delete(t_data, t_size, std::align_val_t{ t_alignment });
					}
				);
			}
			else if constexpr (traits::has_member_operator_delete_v<T, std::size_t>)
			{
				t_info.set_deallocator(
					[](info::type_info const&, void* t_data, std::size_t t_size, std::size_t /*t_alignment*/) noexcept
					{
						T::operator delete(t_data, t_size);
					}
				);
			}
		}

		if constexpr (std::is_array_v<T>)
		{
			if constexpr (is_nontrivially_default_constructible)
			{
				t_info.set_default_constructor(
					[](info::type_info const&, void* t_address, bool t_value_initialize)
					{
						using element_type = std::remove_all_extents_t<T>;
						if (t_value_initialize)
						{
							for_each_array_element(t_address, [](element_type* element) { ::new (element) element_type(); });
						}
						else
						{
							for_each_array_element(t_address, [](element_type* element) { ::new (element) element_type; });
						}
					}
				);
			}

			if constexpr (is_nontrivially_copy_constructible)
			{
				t_info.set_copy_constructor(
					[](info::type_info const&, void* t_address, void const* t_other)
					{
						using element_type = std::remove_all_extents_t<T>;
						element_type const* other_element = static_cast<element_type const*>(t_other);
						for_each_array_element(t_address, [&](element_type* element) { ::new (element) element_type(*(other_element++)); });
					}
				);
			}

			if constexpr (is_nontrivially_move_constructible)
			{
				t_info.set_move_constructor(
					[](info::type_info const&, void* t_address, void* t_other) noexcept
					{
						using element_type = std::remove_all_extents_t<T>;
						element_type* other_element = static_cast<element_type*>(t_other);
						for_each_array_element(t_address, [&](element_type* element) noexcept { ::new (element) element_type(std::move(*(other_element++))); });
					}
				);
			}

			if constexpr (is_nontrivially_destructible)
			{
				t_info.set_destructor(
					[](info::type_info const&, void* t_object) noexcept
					{
						using element_type = std::remove_all_extents_t<T>;
						for_each_array_element(t_object, [](element_type* element) noexcept { element->~element_type(); });
					}
				);
			}

			if constexpr (is_nontrivially_copy_assignable)
			{
				t_info.set_copy_assignment_operator(
					[](info::type_info const&, void* t_object, void const* t_other)
					{
						using element_type = std::remove_all_extents_t<T>;
						element_type const* other_element = static_cast<element_type const*>(t_other);
						for_each_array_element(t_object, [&](element_type* element) { *element = *(other_element++); });
					}
				);
			}

			if constexpr (is_nontrivially_move_assignable)
			{
				t_info.set_move_assignment_operator(
					[](info::type_info const&, void* t_object, void* t_other) noexcept
					{
						using element_type = std::remove_all_extents_t<T>;
						element_type* other_element = static_cast<element_type*>(t_other);
						for_each_array_element(t_object, [&](element_type* element) noexcept { *element = std::move(*(other_element++)); });
					}
				);
			}
		}
		else // Non-array types.
		{
			if constexpr (is_nontrivially_default_constructible)
			{
				t_info.set_default_constructor(
					[](info::type_info const&, void* t_address, bool t_value_initialize)
					{
						t_value_initialize ? ::new (t_address) T() : ::new (t_address) T;
					}
				);
			}

			if constexpr (is_nontrivially_copy_constructible)
			{
				t_info.set_copy_constructor(
					[](info::type_info const&, void* t_address, void const* t_other)
					{
						::new (t_address) T(*static_cast<T const*>(t_other));
					}
				);
			}

			if constexpr (is_nontrivially_move_constructible)
			{
				t_info.set_move_constructor(
					[](info::type_info const&, void* t_address, void* t_other) noexcept
					{
						::new (t_address) T(std::move(*static_cast<T*>(t_other)));
					}
				);
			}

			if constexpr (is_nontrivially_destructible)
			{
				t_info.set_destructor(
					[](info::type_info const&, void* t_object) noexcept
					{
						static_cast<T*>(t_object)->~T();
					}
				);
			}

			if constexpr (is_nontrivially_copy_assignable)
			{
				t_info.set_copy_assignment_operator(
					[](info::type_info const&, void* t_object, void const* t_other)
					{
						*static_cast<T*>(t_object) = *static_cast<T const*>(t_other);
					}
				);
			}

			if constexpr (is_nontrivially_move_assignable)
			{
				t_info.set_move_assignment_operator(
					[](info::type_info const&, void* t_object, void* t_other) noexcept
					{
						*static_cast<T*>(t_object) = std::move(*static_cast<T*>(t_other));
					}
				);
			}
		}

		// Category-specific properties.
		if constexpr (std::is_pointer_v<T>)
		{
			t_info.set_pointee_type(query_cvr_type<std::remove_pointer_t<T>>());
			// Only pointers to variable (except void*) are dereferenceable.
			if constexpr (std::conjunction_v<traits::is_object_pointer<T>, std::negation<std::is_void<std::remove_pointer_t<T>>>>)
			{
				t_info.set_dereference_operator(
					[](info::type_info const&, void const* t_pointer) -> void const volatile*
					{
						return std::addressof(**static_cast<T const*>(t_pointer));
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
			t_info.set_arguments_types(to_span(type_list_to_cvr_type_array(typename function_traits::arguments_types{})));
		}
		else if constexpr (std::is_array_v<T>)
		{
			using element_type = std::remove_extent_t<T>;
			t_info.set_array_element_type(query_type<element_type>());
		}
	}
}

template<typename T>
template<typename Visitor, typename U, std::enable_if_t<traits::is_bounded_array_v<U>>*>
void _cpp_type::node<T>::for_each_array_element(void* t_array, Visitor&& t_visitor) noexcept(noexcept(std::declval<Visitor&>()(std::declval<std::remove_all_extents_t<U>*>())))
{
	using element_type = std::remove_all_extents_t<T>;
	std::size_t constexpr elements_count = sizeof(T) / sizeof(element_type);
	element_type* element = static_cast<element_type*>(t_array);
	for (std::size_t i = 0; i < elements_count; ++i, ++element)
	{
		t_visitor(element);
	}
}

}
