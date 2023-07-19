//!
//! @file   info/type_info.cc
//! @author KanjiMachine
//! @brief  Description of a type.
//!

#include "info/type_info.h"

// C++
#include <algorithm>
#include <new>
#include <utility>

// km.common
#include <km/math_utils.h>

#include "assert_helper.h"
#include "object.h"
#include "registry.h"
#include "system.h"
#include "system_private.h"
#include "type.h"

namespace km::rtti::info
{

namespace detail_type_info
{

//! @brief Perform in-place value initialization of t_object.
template<typename T>
static void initialize(T& t_object)
{
	::new (&t_object) T{};
}

//! @brief Perform in-place destruction of t_object.
template<typename T>
static void destroy(T& t_object)
{
	t_object.~T();
}

}

type_info::type_info(type_category t_category) :
	basic_info{},
	m_traits{ type_trait::none },
	m_name{},
	m_size{},
	m_alignment{},
	m_allocator{},
	m_deallocator{},
	m_default_constructor{},
	m_copy_constructor{},
	m_move_constructor{},
	m_destructor{},
	m_copy_assignment_operator{},
	m_move_assignment_operator{},
	m_functions{},
	m_category_specific_info{ t_category }
{
	// Register this type with the global registry.
	KM_RTTI_ASSERT(detail_rtti::global_registry != nullptr, "type info object cannot be constructed if the RTTI system is not available.");
	detail_rtti::global_registry->add_type({ this });
}

type_info::~type_info()
{
	// Remove all the attached data and execute the cleanup handlers while this info is still valid.
	cleanup();

	// Unregister this type from the global registry.
	KM_RTTI_ASSERT(detail_rtti::global_registry != nullptr, "type info object cannot be destroyed if the RTTI system is not available.");
	detail_rtti::global_registry->remove_type({ this });
}

bool type_info::set_traits(type_traits t_traits)
{
	// Void types have no custom traits.
	if (m_category_specific_info.category == type_category::void_type)
	{
		return false;
	}

	m_traits = t_traits;
	return true;
}

bool type_info::set_name(std::string_view t_name)
{
	m_name = t_name;
	return true;
}

bool type_info::set_size(std::size_t t_size)
{
	// Void types have no size.
	if (m_category_specific_info.category == type_category::void_type)
	{
		return false;
	}

	m_size = t_size;
	return true;
}

bool type_info::set_alignment(std::size_t t_alignment)
{
	// Void types have no alignment.
	if (m_category_specific_info.category == type_category::void_type)
	{
		return false;
	}

	m_alignment = t_alignment;
	return true;
}

bool type_info::set_allocator(operations::allocator t_allocator)
{
	// Void types cannot be allocated or deallocated.
	if (m_category_specific_info.category == type_category::void_type)
	{
		return false;
	}

	m_allocator = t_allocator;
	return true;
}

bool type_info::set_deallocator(operations::deallocator t_deallocator)
{
	// Void types cannot be allocated or deallocated.
	if (m_category_specific_info.category == type_category::void_type)
	{
		return false;
	}

	m_deallocator = t_deallocator;
	return true;
}

bool type_info::set_default_constructor(operations::default_constructor t_default_constructor)
{
	// Void types cannot have a constructor.
	if (m_category_specific_info.category == type_category::void_type)
	{
		return false;
	}

	m_default_constructor = t_default_constructor;
	return true;
}

bool type_info::set_copy_constructor(operations::copy_constructor t_copy_constructor)
{
	// Void types cannot have a constructor.
	if (m_category_specific_info.category == type_category::void_type)
	{
		return false;
	}

	m_copy_constructor = t_copy_constructor;
	return true;
}

bool type_info::set_move_constructor(operations::move_constructor t_move_constructor)
{
	// Void types cannot have a constructor.
	if (m_category_specific_info.category == type_category::void_type)
	{
		return false;
	}

	m_move_constructor = t_move_constructor;
	return true;
}

bool type_info::set_destructor(operations::destructor t_destructor)
{
	// Void types cannot have a destructor.
	if (m_category_specific_info.category == type_category::void_type)
	{
		return false;
	}

	m_destructor = t_destructor;
	return true;
}

bool type_info::set_copy_assignment_operator(operations::copy_assignment_operator t_copy_assignment_operator)
{
	// Void types cannot have operators.
	if (m_category_specific_info.category == type_category::void_type)
	{
		return false;
	}

	m_copy_assignment_operator = t_copy_assignment_operator;
	return true;
}

bool type_info::set_move_assignment_operator(operations::move_assignment_operator t_move_assignment_operator)
{
	// Void types cannot have operators.
	if (m_category_specific_info.category == type_category::void_type)
	{
		return false;
	}

	m_move_assignment_operator = t_move_assignment_operator;
	return true;
}

bool type_info::add_functions(span<std::unique_ptr<function_info>> t_functions, extenders::info_extender const* t_owner, std::size_t t_begin_index)
{
	// Void types cannot have member functions.
	if (m_category_specific_info.category == type_category::void_type)
	{
		return false;
	}

	// Check that all the functions to add are valid member functions for this type.
	for (auto const& function_info : t_functions)
	{
		if (!function_info || (this != function_info->get_object_type()))
		{
			return false;
		}
	}

	auto const insert =
		[t_owner](std::unique_ptr<function_info> t_info) -> function_data
		{
			return { std::move(t_info), t_owner };
		};

	m_functions.reserve(m_functions.size() + t_functions.get_size());
	if (t_begin_index >= m_functions.size())
	{
		// Append.
		std::transform(
			std::make_move_iterator(t_functions.begin()),
			std::make_move_iterator(t_functions.end()),
			std::back_inserter(m_functions),
			insert);
	}
	else
	{
		// Insert at t_begin_index.
		std::transform(
			std::make_move_iterator(t_functions.begin()),
			std::make_move_iterator(t_functions.end()),
			std::inserter(m_functions, m_functions.begin() + t_begin_index),
			insert);
	}
	return true;
}

bool type_info::remove_functions(std::size_t t_begin_index, std::size_t t_count)
{
	// Void types cannot have member functions.
	if (m_category_specific_info.category == type_category::void_type)
	{
		return false;
	}

	std::size_t const begin_index = std::min(t_begin_index, m_functions.size());
	std::size_t const end_index = std::min(sum_no_overflow(begin_index, t_count), m_functions.size());
	if (begin_index == end_index)
	{
		// Nothing to erase.
		return false;
	}

	m_functions.erase(m_functions.cbegin() + begin_index, m_functions.cbegin() + end_index);
	return true;
}

bool type_info::set_pointee_type(cvr_type t_pointee_type)
{
	// Pointers only.
	if (m_category_specific_info.category != type_category::pointer_type)
	{
		return false;
	}

	m_category_specific_info.pointer_specific.pointee_type = t_pointee_type;
	return true;
}

bool type_info::set_dereference_operator(operations::dereference_operator t_dereference_operator)
{
	// Pointers only.
	if (m_category_specific_info.category != type_category::pointer_type)
	{
		return false;
	}

	m_category_specific_info.pointer_specific.dereference_operator = t_dereference_operator;
	return true;
}

bool type_info::set_underlying_type(type t_underlying_type)
{
	// Enumerations only.
	if (m_category_specific_info.category != type_category::enumeration_type)
	{
		return false;
	}

	m_category_specific_info.enumeration_specific.underlying_type = t_underlying_type;
	return true;
}

bool type_info::set_enumerator_properties_function(operations::enumerator_properties t_enumerator_properties)
{
	// Enumerations only.
	if (m_category_specific_info.category != type_category::enumeration_type)
	{
		return false;
	}

	m_category_specific_info.enumeration_specific.enumerator_properties = t_enumerator_properties;
	return true;
}

bool type_info::set_base_classes(span<base_class_info const> t_base_classes)
{
	// Classes only.
	if (m_category_specific_info.category != type_category::class_type)
	{
		return false;
	}

	// Check that all the base class infos are valid before replacing the current ones.
	for (base_class_info const& base_class : t_base_classes)
	{
		if (!base_class.type.is_class() || (base_class.type_cast == nullptr))
		{
			return false;
		}
	}

	m_category_specific_info.class_specific.base_classes.clear();
	m_category_specific_info.class_specific.base_classes.reserve(t_base_classes.get_size());
	std::copy(t_base_classes.cbegin(), t_base_classes.cend(), std::back_inserter(m_category_specific_info.class_specific.base_classes));
	return true;
}

bool type_info::add_variables(span<std::unique_ptr<variable_info>> t_variables, extenders::info_extender const* t_owner, std::size_t t_begin_index)
{
	// Classes only.
	if (m_category_specific_info.category != type_category::class_type)
	{
		return false;
	}

	// Check that all the variables to add are valid member variables for this type.
	for (auto const& variable_info : t_variables)
	{
		if (!variable_info || (this != variable_info->get_object_type()))
		{
			return false;
		}
	}

	auto const insert =
		[t_owner](std::unique_ptr<variable_info> t_info) -> variable_data
		{
			return { std::move(t_info), t_owner };
		};

	m_category_specific_info.class_specific.variables.reserve(m_category_specific_info.class_specific.variables.size() + t_variables.get_size());
	if (t_begin_index >= m_category_specific_info.class_specific.variables.size())
	{
		// Append.
		std::transform(
			std::make_move_iterator(t_variables.begin()),
			std::make_move_iterator(t_variables.end()),
			std::back_inserter(m_category_specific_info.class_specific.variables),
			insert);
	}
	else
	{
		// Insert at t_index.
		std::transform(
			std::make_move_iterator(t_variables.begin()),
			std::make_move_iterator(t_variables.end()),
			std::inserter(m_category_specific_info.class_specific.variables, m_category_specific_info.class_specific.variables.begin() + t_begin_index),
			insert);
	}
	return true;
}

bool type_info::remove_variables(std::size_t t_begin_index, std::size_t t_count)
{
	// Classes only.
	if (m_category_specific_info.category != type_category::class_type)
	{
		return false;
	}

	std::size_t const begin_index = std::min(t_begin_index, m_category_specific_info.class_specific.variables.size());
	std::size_t const end_index = std::min(sum_no_overflow(begin_index, t_count), m_category_specific_info.class_specific.variables.size());
	if (begin_index == end_index)
	{
		// Nothing to erase.
		return false;
	}

	m_category_specific_info.class_specific.variables.erase(m_category_specific_info.class_specific.variables.cbegin() + begin_index, m_category_specific_info.class_specific.variables.cbegin() + end_index);
	return true;
}

bool type_info::set_return_type(cvr_type t_return_type)
{
	// Functions only.
	if (m_category_specific_info.category != type_category::function_type)
	{
		return false;
	}

	m_category_specific_info.function_specific.return_type = t_return_type;
	return true;
}

bool type_info::set_argument_types(span<cvr_type const> t_argument_types)
{
	// Functions only.
	if (m_category_specific_info.category != type_category::function_type)
	{
		return false;
	}

	// Check that all the argument types are valid before replacing the current ones.
	for (cvr_type const& argument_type : t_argument_types)
	{
		if (!argument_type.is_valid())
		{
			return false;
		}
	}

	m_category_specific_info.function_specific.argument_types.clear();
	m_category_specific_info.function_specific.argument_types.reserve(t_argument_types.get_size());
	std::copy(t_argument_types.cbegin(), t_argument_types.cend(), std::back_inserter(m_category_specific_info.function_specific.argument_types));
	return true;
}

void type_info::remove_extensions(extenders::info_extender const& t_owner)
{
	basic_info::remove_extensions(t_owner);

	auto const filter =
		[&t_owner](auto const& t_data) -> bool
		{
			if (&t_owner == t_data.owner)
			{
				return true;
			}

			// The data is not removed, but it might have extensions owned by t_owner.
			t_data.data->remove_extensions(t_owner);
			return false;
		};

	m_functions.erase(
		std::remove_if(
			m_functions.begin(),
			m_functions.end(),
			filter),
		m_functions.end());

	if (m_category_specific_info.category == type_category::class_type)
	{
		m_category_specific_info.class_specific.variables.erase(
			std::remove_if(
				m_category_specific_info.class_specific.variables.begin(),
				m_category_specific_info.class_specific.variables.end(),
				filter),
			m_category_specific_info.class_specific.variables.end());
	}
}

type_info::_category_specific_info::_category_specific_info(type_category t_category) :
	category{ t_category }
{
	// Initialize the union members according to the category.
	switch (category)
	{
	case type_category::pointer_type:
		detail_type_info::initialize(pointer_specific.pointee_type);
		detail_type_info::initialize(pointer_specific.dereference_operator);
		break;

	case type_category::enumeration_type:
		detail_type_info::initialize(enumeration_specific.underlying_type);
		detail_type_info::initialize(enumeration_specific.enumerator_properties);
		break;

	case type_category::class_type:
		detail_type_info::initialize(class_specific.base_classes);
		detail_type_info::initialize(class_specific.variables);
		break;

	case type_category::function_type:
		detail_type_info::initialize(function_specific.return_type);
		detail_type_info::initialize(function_specific.argument_types);
		break;

	default:
		break;
	}
}

type_info::_category_specific_info::~_category_specific_info()
{
	// Destroy the union members according to the category.
	switch (category)
	{
	case type_category::pointer_type:
		detail_type_info::destroy(pointer_specific.dereference_operator);
		detail_type_info::destroy(pointer_specific.pointee_type);
		break;

	case type_category::enumeration_type:
		detail_type_info::destroy(enumeration_specific.enumerator_properties);
		detail_type_info::destroy(enumeration_specific.underlying_type);
		break;

	case type_category::class_type:
		detail_type_info::destroy(class_specific.variables);
		detail_type_info::destroy(class_specific.base_classes);
		break;

	case type_category::function_type:
		detail_type_info::destroy(function_specific.return_type);
		detail_type_info::destroy(function_specific.argument_types);
		break;

	default:
		break;
	}
}

}
