//!
//! \file   info/type_info.cc
//! \author KanjiMachine
//! \brief  Description of a type.
//!

#include "info/type_info.h"

// C++
#include <algorithm>
#include <new>
#include <utility>

// km.common
#include <km/math_utils.h>

#include "assert.h"
#include "extensions/token.h"
#include "object.h"
#include "registry.h"
#include "system.h"
#include "system_private.h"
#include "type.h"

namespace km::rtti::info
{

namespace _type_info
{

//! \brief Type removed signal.
//! \param t_type Identifier of the type being removed.
static signal<type /*t_type*/> signal_removed;

//! \brief Check if the given category is an 'object' category (non-void and non-function type).
//! \param t_category The type category to check.
//! \return true if it's an object category; false otherwise.
static bool is_object_category(type_category t_category) noexcept
{
	return (t_category != type_category::void_type) && (t_category != type_category::function_type);
}

//! \brief Perform in-place value initialization of t_object.
template<typename T>
static void initialize(T& t_object)
{
	::new (&t_object) T{};
}

//! \brief Perform in-place destruction of t_object.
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
	KM_RTTI_ASSERT(
		detail_rtti::global_registry_instance != nullptr,
		"type info object cannot be constructed if the RTTI system is not available."
	);
	detail_rtti::global_registry_instance->add_type(this);

	extensions::signal_token_removed.connect(*this, &type_info::on_token_removed);
}

type_info::~type_info()
{
	_type_info::signal_removed(this);

	// Unregister this type from the global registry.
	KM_RTTI_ASSERT_NOEXCEPT(
		detail_rtti::global_registry_instance != nullptr,
		"type info object cannot be destroyed if the RTTI system is not available."
	);
	detail_rtti::global_registry_instance->remove_type(this);
}

bool type_info::set_traits(type_traits t_traits)
{
	if (_type_info::is_object_category(m_category_specific_info.category))
	{
		m_traits = t_traits;
		_update_automatic_traits();
		return true;
	}
	return false;
}

bool type_info::set_name(const_string_view t_name)
{
	m_name = t_name;
	return true;
}

bool type_info::set_size(std::size_t t_size)
{
	if (
		(m_size != t_size) &&
		_type_info::is_object_category(m_category_specific_info.category)
	)
	{
		m_size = t_size;
		_update_automatic_traits();
		return true;
	}
	return false;
}

bool type_info::set_alignment(std::size_t t_alignment)
{
	if (
		(m_alignment != t_alignment) &&
		_type_info::is_object_category(m_category_specific_info.category) &&
		((t_alignment == 0) || is_power_of_2(t_alignment))
	)
	{
		m_alignment = t_alignment;
		_update_automatic_traits();
		return true;
	}

	return false;
}

bool type_info::set_allocator(operations::allocator t_allocator)
{
	if (_type_info::is_object_category(m_category_specific_info.category))
	{
		m_allocator = t_allocator;
		return false;
	}
	return true;
}

bool type_info::set_deallocator(operations::deallocator t_deallocator)
{
	if (_type_info::is_object_category(m_category_specific_info.category))
	{
		m_deallocator = t_deallocator;
		return false;
	}
	return true;
}

bool type_info::set_default_constructor(operations::default_constructor t_default_constructor)
{
	if (_type_info::is_object_category(m_category_specific_info.category))
	{
		m_default_constructor = t_default_constructor;
		if (m_default_constructor)
		{
			// Force the trait.
			m_traits.add(type_trait::default_constructible);
		}
		return true;
	}
	return false;
}

bool type_info::set_copy_constructor(operations::copy_constructor t_copy_constructor)
{
	if (_type_info::is_object_category(m_category_specific_info.category))
	{
		m_copy_constructor = t_copy_constructor;
		if (m_copy_constructor)
		{
			// Force the trait.
			m_traits.add(type_trait::copy_constructible);
		}
		return true;
	}
	return false;
}

bool type_info::set_move_constructor(operations::move_constructor t_move_constructor)
{
	if (_type_info::is_object_category(m_category_specific_info.category))
	{
		m_move_constructor = t_move_constructor;
		if (m_move_constructor)
		{
			// Force the trait.
			m_traits.add(type_trait::move_constructible);
		}
		return true;
	}
	return false;
}

bool type_info::set_destructor(operations::destructor t_destructor)
{
	if (_type_info::is_object_category(m_category_specific_info.category))
	{
		m_destructor = t_destructor;
		if (m_destructor)
		{
			// Force the trait.
			m_traits.add(type_trait::destructible);
		}
		return true;
	}
	return false;
}

bool type_info::set_copy_assignment_operator(operations::copy_assignment_operator t_copy_assignment_operator)
{
	if (_type_info::is_object_category(m_category_specific_info.category))
	{
		m_copy_assignment_operator = t_copy_assignment_operator;
		if (m_copy_assignment_operator)
		{
			// Force the trait.
			m_traits.add(type_trait::copy_assignable);
		}
		return true;
	}
	return false;
}

bool type_info::set_move_assignment_operator(operations::move_assignment_operator t_move_assignment_operator)
{
	if (_type_info::is_object_category(m_category_specific_info.category))
	{
		m_move_assignment_operator = t_move_assignment_operator;
		if (m_move_assignment_operator)
		{
			// Force the trait.
			m_traits.add(type_trait::move_assignable);
		}
		return true;
	}
	return false;
}

bool type_info::add_functions(span<std::unique_ptr<function_info>> t_functions, extensions::token const* t_token, std::size_t t_begin_index)
{
	// Non-object types cannot have member functions.
	if (_type_info::is_object_category(m_category_specific_info.category))
	{
		// Check that all the functions to add are valid member functions for this type.
		for (std::unique_ptr<function_info> const& function_info : t_functions)
		{
			if ((function_info == nullptr) || (function_info->get_object_type() != this))
			{
				return false;
			}
		}

		auto const insert =
			[t_token](std::unique_ptr<function_info> t_info) -> function_data
			{
				return { std::move(t_info), t_token };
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
	return false;
}

bool type_info::remove_functions(std::size_t t_begin_index, std::size_t t_count)
{
	// Non-object types cannot have member functions.
	if (_type_info::is_object_category(m_category_specific_info.category))
	{
		std::size_t const begin_index = std::min(t_begin_index, m_functions.size());
		std::size_t const end_index = std::min(sum_no_overflow(begin_index, t_count), m_functions.size());
		if (begin_index != end_index)
		{
			m_functions.erase(m_functions.cbegin() + begin_index, m_functions.cbegin() + end_index);
			return true;
		}
		// Nothing to erase.
	}
	return false;
}

bool type_info::set_pointee_type(cvr_type t_pointee_type)
{
	if (m_category_specific_info.category == type_category::pointer_type)
	{
		m_category_specific_info.pointer_specific.pointee_type = t_pointee_type;
		return true;
	}
	return false;
}

bool type_info::set_dereference_operator(operations::dereference_operator t_dereference_operator)
{
	if (m_category_specific_info.category == type_category::pointer_type)
	{
		m_category_specific_info.pointer_specific.dereference_operator = t_dereference_operator;
		return true;
	}
	return false;
}

bool type_info::set_underlying_type(type t_underlying_type)
{
	if (m_category_specific_info.category == type_category::enumeration_type)
	{
		if (!t_underlying_type.is_valid() || t_underlying_type.is_object())
		{
			m_category_specific_info.enumeration_specific.underlying_type = t_underlying_type;
			return true;
		}
	}
	return false;
}

bool type_info::set_enumerator_properties_function(operations::enumerator_properties t_enumerator_properties)
{
	if (m_category_specific_info.category == type_category::enumeration_type)
	{
		m_category_specific_info.enumeration_specific.enumerator_properties = t_enumerator_properties;
		return true;
	}
	return false;
}

bool type_info::set_base_classes(span<base_class_info const> t_base_classes)
{
	if (m_category_specific_info.category == type_category::class_type)
	{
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
	return false;
}

bool type_info::add_variables(span<std::unique_ptr<variable_info>> t_variables, extensions::token const* t_token, std::size_t t_begin_index)
{
	if (m_category_specific_info.category == type_category::class_type)
	{
		// Check that all the variables to add are valid member variables for this type.
		for (std::unique_ptr<variable_info> const& variable_info : t_variables)
		{
			if ((variable_info == nullptr) || (variable_info->get_object_type() != this))
			{
				return false;
			}
		}

		auto const insert =
			[t_token](std::unique_ptr<variable_info> t_info) -> variable_data
			{
				return { std::move(t_info), t_token };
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
	return false;
}

bool type_info::remove_variables(std::size_t t_begin_index, std::size_t t_count)
{
	if (m_category_specific_info.category == type_category::class_type)
	{
		std::size_t const begin_index = std::min(t_begin_index, m_category_specific_info.class_specific.variables.size());
		std::size_t const end_index = std::min(sum_no_overflow(begin_index, t_count), m_category_specific_info.class_specific.variables.size());
		if (begin_index != end_index)
		{
			m_category_specific_info.class_specific.variables.erase(m_category_specific_info.class_specific.variables.cbegin() + begin_index, m_category_specific_info.class_specific.variables.cbegin() + end_index);
			return true;
		}
		// Nothing to erase.
	}
	return false;
}

bool type_info::set_return_type(cvr_type t_return_type)
{
	if (m_category_specific_info.category == type_category::function_type)
	{
		if (!t_return_type.is_valid() || t_return_type.get_unqualified_type().is_void() || t_return_type.get_unqualified_type().is_object())
		{
			m_category_specific_info.function_specific.return_type = t_return_type;
			return true;
		}
	}
	return false;
}

bool type_info::set_arguments_types(span<cvr_type const> t_arguments_types)
{
	if (m_category_specific_info.category == type_category::function_type)
	{
		// Check that all the argument types are valid before replacing the current ones.
		for (cvr_type const& argument_type : t_arguments_types)
		{
			if (!argument_type.get_unqualified_type().is_object())
			{
				return false;
			}
		}

		m_category_specific_info.function_specific.arguments_types.clear();
		m_category_specific_info.function_specific.arguments_types.reserve(t_arguments_types.get_size());
		std::copy(t_arguments_types.cbegin(), t_arguments_types.cend(), std::back_inserter(m_category_specific_info.function_specific.arguments_types));
		return true;
	}
	return false;
}

bool type_info::set_array_element_type(type t_element_type)
{
	if (m_category_specific_info.category == type_category::array_type)
	{
		if (!t_element_type.is_valid() || t_element_type.is_object())
		{
			m_category_specific_info.array_specific.element_type = t_element_type;
			return true;
		}
	}
	return false;
}

void type_info::_update_automatic_traits()
{
	m_traits.remove(type_trait::object_type | type_trait::aligned_type | type_trait::can_use_object_local_storage);
	if ((m_size > 0) && (m_alignment > 0))
	{
		m_traits.add(type_trait::object_type);
		// An object type is an aligned type if its size is a multiple of its alignment.
		if ((m_size % m_alignment) == 0)
		{
			m_traits.add(type_trait::aligned_type);
		}

		if constexpr (object::has_local_storage())
		{
			// An object _can_ be stored in local storage if the following conditions are met:
			// - The storage satisfies the size and alignment requirements of the type;
			// - The type is a destructible and move-constructible object type (moving object via std::move() performs move-construction of local values in the new object).
			if (
				m_traits.has_all(info::type_trait::destructible | info::type_trait::move_constructible) &&
				(m_size <= object::local_storage_size) &&
				(m_alignment <= object::local_storage_alignment)
			)
			{
				m_traits.add(type_trait::can_use_object_local_storage);
			}
		}
	}
}

void type_info::on_token_removed(extensions::token const* t_token)
{
	auto const filter = [t_token](auto const& t_data) { return t_token == t_data.owner; };

	auto const functions_it = std::remove_if(m_functions.begin(), m_functions.end(), filter);
	m_functions.erase(functions_it, m_functions.end());

	if (m_category_specific_info.category == type_category::class_type)
	{
		auto& variables = m_category_specific_info.class_specific.variables;
		auto const variables_it = std::remove_if(variables.begin(), variables.end(), filter);
		variables.erase(variables_it, variables.end());
	}
}

type_info::_category_specific_info::_category_specific_info(type_category t_category) :
	category{ t_category }
{
	// Initialize the union members according to the category.
	switch (category)
	{
	case type_category::pointer_type:
		_type_info::initialize(pointer_specific.pointee_type);
		_type_info::initialize(pointer_specific.dereference_operator);
		break;

	case type_category::enumeration_type:
		_type_info::initialize(enumeration_specific.underlying_type);
		_type_info::initialize(enumeration_specific.enumerator_properties);
		break;

	case type_category::class_type:
		_type_info::initialize(class_specific.base_classes);
		_type_info::initialize(class_specific.variables);
		break;

	case type_category::function_type:
		_type_info::initialize(function_specific.return_type);
		_type_info::initialize(function_specific.arguments_types);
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
		_type_info::destroy(pointer_specific.dereference_operator);
		_type_info::destroy(pointer_specific.pointee_type);
		break;

	case type_category::enumeration_type:
		_type_info::destroy(enumeration_specific.enumerator_properties);
		_type_info::destroy(enumeration_specific.underlying_type);
		break;

	case type_category::class_type:
		_type_info::destroy(class_specific.variables);
		_type_info::destroy(class_specific.base_classes);
		break;

	case type_category::function_type:
		_type_info::destroy(function_specific.return_type);
		_type_info::destroy(function_specific.arguments_types);
		break;

	default:
		break;
	}
}

}

namespace km::rtti
{

KM_RTTI_API signal_sink<type> signal_type_removed = info::_type_info::signal_removed.sink();

}
