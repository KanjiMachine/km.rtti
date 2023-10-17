//!
//! @file   object.cc
//! @author KanjiMachine
//! @brief  Type-erased object container.
//!

#include "object.h"

// C++
#include <algorithm>
#include <cstring>
#include <vector>

// km.common
#include <km/span_utils.h>

#include "assert.h"
#include "variable.h"
#include "details/allocation.h"
#include "details/function_invocation.h"
#include "info/type_info.h"

namespace km::rtti
{

object::object() :
	m_type{},
	m_traits{ value_trait::none }
{
	m_storage.pointer_data = nullptr;
}

object::object(object const& t_other) :
	object{}
{
	copy_from(t_other);
}

object::object(object&& t_other) :
	object{}
{
	move_from(std::move(t_other));
}

object::~object()
{
	destroy();
}

object& object::operator=(object const& t_other)
{
	if (this != &t_other)
	{
		copy_from(t_other);
	}

	return *this;
}

object& object::operator=(object&& t_other)
{
	if (this != &t_other)
	{
		move_from(std::move(t_other));
	}

	return *this;
}

void* object::cast(type t_type) const
{
	// Prevent cv-qualifiers from being casted away.
	if (is_const() || is_volatile())
	{
		return nullptr;
	}

	return const_cast<void*>(cast_const_volatile(t_type));
}

void const* object::cast_const(type t_type) const
{
	// Prevent volatile-ness from being casted away.
	if (is_volatile())
	{
		return nullptr;
	}

	return const_cast<void const*>(cast_const_volatile(t_type));
}

void volatile* object::cast_volatile(type t_type) const
{
	// Prevent const-ness from being casted away.
	if (is_const())
	{
		return nullptr;
	}

	return const_cast<void volatile*>(cast_const_volatile(t_type));
}

void const volatile* object::cast_const_volatile(type t_type) const
{
	void const volatile* const data = get_data();
	if (m_type == t_type)
	{
		// Same type.
		return data;
	}

	// Go through the type and cast to the base class.
	return m_type.upcast(t_type, data);
}

namespace detail_object
{

//! @brief Determine whether an object of the given type can be stored in an object's local storage or not.
//! @return true if it's ok to use the local storage, false otherwise.
static bool can_store_locally(info::type_info const& t_info)
{
	if constexpr (object::has_local_storage())
	{
		// An object can be stored in local storage if the following conditions are met:
		// - The type doesn't have the always_allocated trait (it disables the use of local storage for the type);
		// - The storage satisfies the size and alignment requirements of the type;
		// - The type is move-constructible (moving object via std::move() requires local values to be move-constructed into the new object).
		return
			!t_info.get_traits().has_any(info::type_trait::always_allocated) &&
			(t_info.get_size() <= object::local_storage_size) &&
			(t_info.get_alignment() <= object::local_storage_alignment) &&
			t_info.get_traits().has_any(info::type_trait::move_constructible);
	}
	else
	{
		// Local storage is disabled.
		return false;
	}
}

}

bool object::create(default_initialization_tag, type t_type)
{
	// Cannot create another value if there's one already.
	if (m_type.is_valid() || !t_type.is_valid())
	{
		return false;
	}

	info::type_info const& info = *(t_type.m_info);
	if (!info.get_traits().has_all(info::type_trait::default_constructible | info::type_trait::destructible))
	{
		// The type is not default constructible or not destructible.
		return false;
	}

	if (!allocate(t_type))
	{
		// Memory allocation for value failed.
		return false;
	}

	// Invoke the custom default constructor if available.
	// Nothing to do for trivially default constructible types.
	if (info.get_default_constructor())
	{
		info.get_default_constructor()(info, get_data(), false);
	}

	return true;
}

bool object::create(value_initialization_tag, type t_type)
{
	// Cannot create another value if there's one already.
	if (m_type.is_valid() || !t_type.is_valid())
	{
		return false;
	}

	info::type_info const& info = *(t_type.m_info);
	if (!info.get_traits().has_all(info::type_trait::default_constructible | info::type_trait::destructible))
	{
		// The type is not default constructible or not destructible.
		return false;
	}

	if (!allocate(t_type))
	{
		// Memory allocation for value failed.
		return false;
	}

	// Invoke the custom default constructor if available.
	void* const data = get_data();
	if (info.get_default_constructor())
	{
		info.get_default_constructor()(info, data, true);
	}
	else
	{
		// Use std::memset() for trivially default constructible types.
		std::memset(data, 0, info.get_size());
	}

	return true;
}

bool object::create(copy_initialization_tag, type t_type, void const* t_other)
{
	// Cannot create another value if there's one already.
	if (m_type.is_valid() || !t_type.is_valid() || (t_other == nullptr))
	{
		return false;
	}

	info::type_info const& info = *(t_type.m_info);
	if (!info.get_traits().has_all(info::type_trait::copy_constructible | info::type_trait::destructible))
	{
		// The type is not copy constructible or not destructible.
		return false;
	}

	if (!allocate(t_type))
	{
		// Memory allocation for value failed.
		return false;
	}

	// Invoke the custom copy constructor if available.
	void* const data = get_data();
	if (info.get_copy_constructor())
	{
		info.get_copy_constructor()(info, data, t_other);
	}
	else
	{
		// Use std::memcpy() for trivially copy constructible types.
		std::memcpy(data, t_other, info.get_size());
	}

	return true;
}

bool object::create(move_initialization_tag, type t_type, void* t_other)
{
	// Cannot create another value if there's one already.
	if (m_type.is_valid() || !t_type.is_valid() || (t_other == nullptr))
	{
		return false;
	}

	info::type_info const& info = *(t_type.m_info);
	if (!info.get_traits().has_all(info::type_trait::move_constructible | info::type_trait::destructible))
	{
		// The type is not move constructible or not destructible.
		return false;
	}

	if (!allocate(t_type))
	{
		// Memory allocation for value failed.
		return false;
	}

	// Invoke the custom move constructor if available.
	void* const data = get_data();
	if (info.get_move_constructor())
	{
		info.get_move_constructor()(info, data, t_other);
	}
	else
	{
		// Use std::memcpy() for trivially move constructible types.
		std::memcpy(data, t_other, info.get_size());
	}

	return true;
}

bool object::create(custom_initialization_tag, type t_type, span<object const> t_args)
{
	// Cannot create another value if there's one already.
	if (m_type.is_valid() || !t_type.is_valid())
	{
		return false;
	}

	info::type_info const& info = *(t_type.m_info);
	if (!info.get_traits().has_any(info::type_trait::destructible))
	{
		// The type is not destructible.
		return false;
	}

	// Find a constructor function that accepts the given arguments.
	std::vector<cvr_type> argument_types;
	argument_types.reserve(t_args.get_size());
	std::transform(
		t_args.cbegin(),
		t_args.cend(),
		std::back_inserter(argument_types),
		[](object const& t_object) { return t_object.get_cvr_type(); });

	function const constructor = m_type.find_constructor(to_span(argument_types), lookup_option::actual_arguments | lookup_option::default_arguments);
	argument_types.clear();
	if (!constructor)
	{
		// Couldn't find a compatible constructor.
		return false;
	}

	// Invoke the constructor.
	function_helpers::object_return_value return_value(*this, cvr_type{ t_type });
	return function_helpers::invoke(*constructor.m_info, return_value, nullptr, t_args);
}

bool object::create(reference_initialization_tag, type t_type, void* t_object)
{
	// Cannot create another value if there's one already.
	if (m_type.is_valid() || !t_type.is_valid() || (t_object == nullptr))
	{
		return false;
	}

	m_storage.pointer_data = t_object;
	m_traits = value_trait::is_reference;
	m_type = t_type;
	return true;
}

bool object::create(const_reference_initialization_tag, type t_type, void const* t_object)
{
	// Cannot create another value if there's one already.
	if (m_type.is_valid() || !t_type.is_valid() || (t_object == nullptr))
	{
		return false;
	}

	m_storage.pointer_data = const_cast<void*>(t_object);
	m_traits = value_trait::is_const | value_trait::is_reference;
	m_type = t_type;
	return true;
}

bool object::create(volatile_reference_initialization_tag, type t_type, void volatile* t_object)
{
	// Cannot create another value if there's one already.
	if (m_type.is_valid() || !t_type.is_valid() || (t_object == nullptr))
	{
		return false;
	}

	m_storage.pointer_data = const_cast<void*>(t_object);
	m_traits = value_trait::is_volatile | value_trait::is_reference;
	m_type = t_type;
	return true;
}

bool object::create(const_volatile_reference_initialization_tag, type t_type, void const volatile* t_object)
{
	// Cannot create another value if there's one already.
	if (m_type.is_valid() || !t_type.is_valid() || (t_object == nullptr))
	{
		return false;
	}

	m_storage.pointer_data = const_cast<void*>(t_object);
	m_traits = value_trait::is_const | value_trait::is_volatile | value_trait::is_reference;
	m_type = t_type;
	return true;
}

bool object::create(no_initialization_tag, type t_type)
{
	// Cannot create another value if there's one already.
	if (m_type.is_valid() || !t_type.is_valid())
	{
		return false;
	}

	info::type_info const& info = *(t_type.m_info);
	if (!info.get_traits().has_any(info::type_trait::destructible))
	{
		// The type is not destructible.
		return false;
	}

	if (!allocate(t_type))
	{
		// Memory allocation for value failed.
		return false;
	}

	// The object is considered uninitialized until set_initialized() is called.
	m_traits.add(value_trait::uninitialized);

	return true;
}

bool object::destroy()
{
	if (!m_type.is_valid())
	{
		// Nothing to destroy.
		return false;
	}

	if (!is_reference())
	{
		info::type_info const& info = *(m_type.m_info);

		if (!is_uninitialized() && info.get_destructor())
		{
			// Invoke the custom destructor if available.
			// Nothing to do for trivially destructible types.
			info.get_destructor()(info, get_data());
		}

		if (!is_local())
		{
			// Deallocate the object's memory.
			type_helpers::deallocate(info, m_storage.pointer_data);
		}
	}

	m_type = {};
	m_storage.pointer_data = nullptr;
	m_traits = value_trait::none;

	return true;
}

object object::convert(type t_type) const
{
	// Empty objects cannot be converted.
	if (is_empty() || !t_type.is_valid())
	{
		return {};
	}

	// This is not supported for volatile values; a converter function is required for those.
	if (!is_volatile() && (t_type == m_type))
	{
		// Conversion to the same type is trivial. Return a copy.
		return copy();
	}

	lookup_options const options =
		(lookup_option::const_this * is_const()) |
		(lookup_option::volatile_this * is_volatile());

	// Try with converting constructors first.
	function converter = t_type.find_converting_constructor(m_type, options);
	if (converter.is_valid())
	{
		// Invoke the constructor.
		// If the invocation fails then result object will remain empty.
		object result;
		function_helpers::object_return_value return_value(result, cvr_type{ t_type });
		function_helpers::invoke(*converter.m_info, return_value, nullptr, { this, 1 });
		return result;
	}

	// Try with conversion operators.
	converter = m_type.find_conversion_operator(t_type, options);
	if (converter.is_valid())
	{
		// Invoke the conversion operator.
		// If the invocation fails then result object will remain empty.
		object result;
		function_helpers::object_return_value return_value(result, cvr_type{ t_type });
		function_helpers::invoke(*converter.m_info, return_value, get_data(), {});
		return result;
	}

	// No conversion path to the destination type.
	return {};
}

bool object::assign(copy_initialization_tag, object const& t_other) const
{
	// The types must be the same, no slicing allowed.
	if (is_empty() || is_const() || is_volatile() || t_other.is_volatile() || (m_type != t_other.m_type))
	{
		return false;
	}

	info::type_info const& info = *(m_type.m_info);
	if (!info.get_traits().has_any(info::type_trait::copy_assignable))
	{
		// Not copy assignable.
		return false;
	}

	void* const data = get_data();
	void const* const other_data = t_other.get_data();
	if (info.get_copy_assignment_operator())
	{
		// Use copy assignment operator.
		info.get_copy_assignment_operator()(info, data, other_data);
	}
	else
	{
		// The type is trivially copy assignable; use std::memcpy.
		// Guard against self-assignment.
		if (data != other_data)
		{
			std::memcpy(data, other_data, info.get_size());
		}
	}

	return true;
}

bool object::assign(move_initialization_tag, object const& t_other) const
{
	// The types must be the same, no slicing allowed.
	if (is_empty() || is_const() || t_other.is_const() || is_volatile() || t_other.is_volatile() || (m_type != t_other.m_type))
	{
		return false;
	}

	info::type_info const& info = *(m_type.m_info);
	if (!info.get_traits().has_any(info::type_trait::move_assignable))
	{
		// Not move assignable.
		return false;
	}

	void* const data = get_data();
	void* const other_data = t_other.get_data();
	if (info.get_move_assignment_operator())
	{
		// Use move assignment operator.
		info.get_move_assignment_operator()(info, data, other_data);
	}
	else
	{
		// The type is trivially move assignable; use std::memcpy.
		// Guard against self-assignment.
		if (data != other_data)
		{
			std::memcpy(data, other_data, info.get_size());
		}
	}

	return true;
}

object object::copy() const
{
	if (is_volatile())
	{
		return {};
	}

	object reference;
	reference.create(copy_initialization, m_type, get_data());
	return reference;
}

object object::move() const
{
	if (is_const() || is_volatile())
	{
		return {};
	}

	object reference;
	reference.create(move_initialization, m_type, get_data());
	return reference;
}

object object::reference() const
{
	void* const data = get_data();
	object reference;
	if (is_volatile())
	{
		if (is_const())
		{
			reference.create(const_volatile_reference_initialization, m_type, data);
		}
		else
		{
			reference.create(volatile_reference_initialization, m_type, data);
		}
	}
	else
	{
		if (is_const())
		{
			reference.create(const_reference_initialization, m_type, data);
		}
		else
		{
			reference.create(reference_initialization, m_type, data);
		}
	}
	return reference;
}

object object::const_reference() const
{
	void* const data = get_data();
	object reference;
	if (is_volatile())
	{
		reference.create(const_volatile_reference_initialization, m_type, data);
	}
	else
	{
		reference.create(const_reference_initialization, m_type, data);
	}
	return reference;
}

object object::volatile_reference() const
{
	void* const data = get_data();
	object reference;
	if (is_const())
	{
		reference.create(const_volatile_reference_initialization, m_type, data);
	}
	else
	{
		reference.create(volatile_reference_initialization, m_type, data);
	}
	return reference;
}

object object::const_volatile_reference() const
{
	object reference;
	reference.create(const_volatile_reference_initialization, m_type, get_data());
	return reference;
}

object object::dereference() const
{
	if (!m_type.can_be_dereferenced())
	{
		// Not a dereferenceable pointer.
		return {};
	}

	void* const data = get_data();
	void const volatile* pointee_data;
	if (is_volatile())
	{
		// Pass the pointer in the "volatile slot".
		pointee_data = m_type.m_info->get_dereference_operator()(*m_type.m_info, nullptr, data);
	}
	else
	{
		// Pass the pointer in the "non-volatile slot".
		pointee_data = m_type.m_info->get_dereference_operator()(*m_type.m_info, data, nullptr);
	}
	if (pointee_data == nullptr)
	{
		// A null pointer has been dereferenced.
		// Contrary to native C++ code, this is a valid scenario that produces an empty object.
		return {};
	}

	object result;
	cvr_type const& pointee_type = m_type.m_info->get_pointee_type();
	type const pointee_unqualified_type = pointee_type.get_unqualified_type();
	if (pointee_type.is_volatile())
	{
		if (pointee_type.is_const())
		{
			result.create(const_volatile_reference_initialization, pointee_unqualified_type, pointee_data);
		}
		else
		{
			result.create(volatile_reference_initialization, pointee_unqualified_type, const_cast<void volatile*>(pointee_data));
		}
	}
	else
	{
		if (pointee_type.is_const())
		{
			result.create(const_reference_initialization, pointee_unqualified_type, const_cast<void const*>(pointee_data));
		}
		else
		{
			result.create(reference_initialization, pointee_unqualified_type, const_cast<void*>(pointee_data));
		}
	}
	return result;
}

object object::access(const_string_view t_member_variable_name) const
{
	if (is_empty())
	{
		return {};
	}

	return m_type
		.find_variable(t_member_variable_name, lookup_option::base_classes)
		.access(*this);
}

std::optional<object> object::invoke(const_string_view t_member_function_name, span<object const> t_arguments) const
{
	if (is_empty())
	{
		return std::nullopt;
	}

	// Find a suitable function by checking against the arguments types.
	std::vector<cvr_type> argument_types;
	argument_types.reserve(t_arguments.get_size());
	std::transform(
		t_arguments.cbegin(),
		t_arguments.cend(),
		std::back_inserter(argument_types),
		[](object const& t_object) { return t_object.get_cvr_type(); });

	lookup_options const options =
		lookup_option::base_classes |
		lookup_option::actual_arguments |
		lookup_option::default_arguments |
		(lookup_option::const_this * is_const()) |
		(lookup_option::volatile_this * is_volatile());

	return m_type
		.find_function(t_member_function_name, to_span(argument_types), options)
		.invoke(*this, t_arguments);
}

void object::set_const()
{
	m_traits.add(value_trait::is_const);
}

void object::set_initialized()
{
	m_traits.remove(value_trait::uninitialized);
}

void* object::get_data() const
{
	if (is_local())
	{
		return &m_storage.local_data;
	}
	else
	{
		return m_storage.pointer_data;
	}
}

bool object::allocate(type t_type)
{
	info::type_info const& info = *(t_type.m_info);
	if (detail_object::can_store_locally(info))
	{
		// Use local storage.
		m_traits.add(value_trait::local);
	}
	else
	{
		// Allocate memory for the object.
		m_storage.pointer_data = type_helpers::allocate(info);
		if (m_storage.pointer_data == nullptr)
		{
			// Allocation failed.
			return false;
		}
	}

	m_type = t_type;
	return true;
}

void object::copy_from(object const& t_other)
{
	// destroy this object first.
	destroy();

	if (!t_other.is_empty())
	{
		if (t_other.is_reference())
		{
			// Clone the reference itself.
			m_storage.pointer_data = t_other.m_storage.pointer_data;
			m_type = t_other.m_type;
			m_traits = t_other.m_traits;
		}
		else if (!t_other.is_volatile()) // Only references can be volatile so this should not happen.
		{
			// Create a copy.
			create(copy_initialization, t_other.get_type(), t_other.get_data());
		}
	}
}

void object::move_from(object&& t_other)
{
	// Destroy this object first.
	destroy();

	// If the object is not stored in local storage, then we "steal" the pointer instead of invoking the move constructor, even if the object's value is not a reference.

	if (t_other.is_local())
	{
		// Only references can be volatile.
		KM_RTTI_ASSERT(!t_other.is_volatile(), "Found km::rtti::object with local volatile value. This is not supported and should not happen!");

		// We must perform move construction.
		// This requires the type to be both move-constructible and destructible, which should be guaranteed by detail_object::can_store_locally().
		info::type_info const& info = *(t_other.m_type.m_info);
		KM_RTTI_ASSERT(info.get_traits().has_all(info::type_trait::move_constructible | info::type_trait::destructible), "Found km::rtti::object with local value that is neither move-constructible nor destructible. It's not possible to move this object!");

		if (info.get_move_constructor())
		{
			// Use the move constructor.
			info.get_move_constructor()(info, &m_storage.local_data, &t_other.m_storage.local_data);
		}
		else
		{
			// Type is trivially move constructible; use std::memcpy.
			std::memcpy(&m_storage.local_data, &t_other.m_storage.local_data, info.get_size());
		}

		// Destroy the other object.
		// Trivially destructible types do not have a destructor.
		if (info.get_destructor())
		{
			// Use the destructor.
			info.get_destructor()(info, &t_other.m_storage.local_data);
		}
	}
	else
	{
		// "Steal" the pointer.
		m_storage.pointer_data = std::exchange(t_other.m_storage.pointer_data, nullptr);
	}

	m_type = std::move(t_other.m_type);
	m_traits = std::exchange(t_other.m_traits, value_trait::none);
}

}
