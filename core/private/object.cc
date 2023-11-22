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
#include <km/format_string.h>
#include <km/span_utils.h>

#include "assert.h"
#include "variable.h"
#include "details/allocation.h"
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
	_copy_from(t_other);
}

object::object(object&& t_other) :
	object{}
{
	_move_from(std::move(t_other));
}

object::~object()
{
	destroy();
}

object& object::operator=(object const& t_other)
{
	if (this != &t_other)
	{
		// destroy this object first.
		destroy();
		_copy_from(t_other);
	}

	return *this;
}

object& object::operator=(object&& t_other)
{
	if (this != &t_other)
	{
		// Destroy this object first.
		destroy();
		_move_from(std::move(t_other));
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
	void const volatile* const data = _get_data();
	if (m_type == t_type)
	{
		// Same type.
		return data;
	}

	// Go through the type and cast to the base class.
	return m_type.upcast(t_type, data);
}

bool object::create(default_initialization_tag, type t_type)
{
	if (!m_type.is_valid() && t_type.is_default_constructible())
	{
		return _create_value(default_initialization, t_type);
	}
	return false;
}

bool object::create(value_initialization_tag, type t_type)
{
	if (!m_type.is_valid() && t_type.is_default_constructible())
	{
		return _create_value(value_initialization, t_type);
	}
	return false;
}

bool object::create(copy_initialization_tag, type t_type, void const* t_other)
{
	if (!m_type.is_valid() && t_other && t_type.is_copy_constructible())
	{
		return _create_value(copy_initialization, t_type, t_other);
	}
	return false;
}

bool object::create(move_initialization_tag, type t_type, void* t_other)
{
	if (!m_type.is_valid() && t_other && t_type.is_move_constructible())
	{
		return _create_value(move_initialization, t_type, t_other);
	}
	return false;
}

bool object::create(custom_initialization_tag, type t_type, span<object const> t_args)
{
	// Cannot create another value if there's one already.
	if (m_type.is_valid() || !t_type.is_destructible())
	{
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
	return constructor.invoke(t_args, *this);
}

bool object::create(reference_initialization_tag, type t_type, void* t_object)
{
	return _create_reference(reference_initialization, t_type, value_trait::none, t_object);
}

bool object::create(const_reference_initialization_tag, type t_type, void const* t_object)
{
	return _create_reference(const_reference_initialization, t_type, value_trait::is_const, const_cast<void*>(t_object));
}

bool object::create(volatile_reference_initialization_tag, type t_type, void volatile* t_object)
{
	return _create_reference(volatile_reference_initialization, t_type, value_trait::is_volatile, const_cast<void*>(t_object));
}

bool object::create(const_volatile_reference_initialization_tag, type t_type, void const volatile* t_object)
{
	return _create_reference(const_volatile_reference_initialization, t_type, value_trait::is_const | value_trait::is_volatile, const_cast<void*>(t_object));
}

bool object::create(no_initialization_tag, type t_type)
{
	// Cannot create another value if there's one already.
	if (!m_type.is_valid() && t_type.is_destructible())
	{
		if (_allocate(t_type))
		{
			// The object is considered uninitialized until set_initialized() is called.
			m_traits.add(value_trait::uninitialized);
			return true;
		}
		// Memory allocation for value failed.
	}
	return false;
}

bool object::destroy()
{
	if (m_type.is_valid())
	{
		if (is_reference())
		{
			m_type.down();
			m_type = {};
			m_storage.pointer_data = nullptr;
			m_traits = value_trait::none;
		}
		else
		{
			if (!is_uninitialized())
			{
				m_type.destroy(_get_data());
			}
			_deallocate();
		}
		return true;
	}
	return false;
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
		object result;
		if (converter.invoke({ this, 1 }, result))
		{
			return result;
		}
		return {};
	}

	// Try with conversion operators.
	converter = m_type.find_conversion_operator(t_type, options);
	if (converter.is_valid())
	{
		// Invoke the conversion operator.
		object result;
		if (converter.invoke(*this, {}, result))
		{
			return result;
		}
		return {};
	}

	// No conversion path to the destination type.
	return {};
}

bool object::assign(copy_initialization_tag, object const& t_other) const
{
	// Slicing is not allowed.
	if (m_type.is_copy_assignable() && !is_const() && !is_volatile() && !t_other.is_volatile() && (m_type == t_other.m_type))
	{
		return m_type.assign(copy_initialization, _get_data(), t_other._get_data());
	}
	return false;
}

bool object::assign(move_initialization_tag, object const& t_other) const
{
	// Slicing is not allowed.
	if (m_type.is_move_assignable() && !is_const() && !is_volatile() && !t_other.is_const() && !t_other.is_volatile() && (m_type == t_other.m_type))
	{
		return m_type.assign(move_initialization, _get_data(), t_other._get_data());
	}
	return false;
}

object object::copy() const
{
	if (is_volatile())
	{
		return {};
	}

	object reference;
	reference.create(copy_initialization, m_type, _get_data());
	return reference;
}

object object::move() const
{
	if (is_const() || is_volatile())
	{
		return {};
	}

	object reference;
	reference.create(move_initialization, m_type, _get_data());
	return reference;
}

object object::reference() const
{
	void* const data = _get_data();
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
	void* const data = _get_data();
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
	void* const data = _get_data();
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
	reference.create(const_volatile_reference_initialization, m_type, _get_data());
	return reference;
}

object object::dereference() const
{
	object result;
	void const volatile* pointee;
	if (is_volatile())
	{
		// The pointer itself is volatile, so volatile semantics applies when dereferencing it.
		pointee = m_type.dereference_const_volatile(const_cast<void const volatile*>(_get_data()));
	}
	else
	{
		pointee = m_type.dereference_const_volatile(const_cast<void const*>(_get_data()));
	}

	if (pointee)
	{
		// Dereferencing succeeded.
		// Create a reference object from the result.
		cvr_type const pointee_cvr_type = m_type.get_pointee_type();
		type const pointee_type = pointee_cvr_type.get_unqualified_type();
		if (pointee_cvr_type.is_volatile())
		{
			if (pointee_cvr_type.is_const())
			{
				result.create(const_volatile_reference_initialization, pointee_type, pointee);
			}
			else
			{
				result.create(volatile_reference_initialization, pointee_type, const_cast<void volatile*>(pointee));
			}
		}
		else
		{
			if (pointee_cvr_type.is_const())
			{
				result.create(const_reference_initialization, pointee_type, const_cast<void const*>(pointee));
			}
			else
			{
				result.create(reference_initialization, pointee_type, const_cast<void*>(pointee));
			}
		}
	}
	return result;
}

object object::access(const_string_view t_member_variable_name) const
{
	if (!is_empty())
	{
		return m_type
			.find_variable(t_member_variable_name, lookup_option::base_classes)
			.access(*this);
	}
	return {};
}

std::optional<object> object::invoke(const_string_view t_member_function_name, span<object const> t_arguments) const
{
	auto result = std::make_optional<object>();
	if (invoke(t_member_function_name, t_arguments, result.value()))
	{
		return result;
	}

	return std::nullopt;
}

bool object::invoke(const_string_view t_member_function_name, span<object const> t_arguments, object& t_return_value) const
{
	if (!is_empty())
	{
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
			.invoke(*this, t_arguments, t_return_value);
	}

	return false;
}

void object::set_const()
{
	m_traits.add(value_trait::is_const);
}

void object::set_initialized()
{
	m_traits.remove(value_trait::uninitialized);
}

void* object::_get_data() const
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

bool object::_allocate(type t_type)
{
	if (t_type.can_use_object_local_storage())
	{
		m_traits.add(value_trait::local);
	}
	else
	{
		// Allocate memory for the object.
		m_storage.pointer_data = t_type.allocate();
		if (m_storage.pointer_data == nullptr)
		{
			// Allocation failed.
			return false;
		}
	}

	m_type = t_type;
	m_type.up();
	return true;
}

void object::_deallocate()
{
	if (!is_local())
	{
		m_type.deallocate(m_storage.pointer_data);
		m_storage.pointer_data = nullptr;
	}
	m_type.down();
	m_type = {};
	m_traits = value_trait::none;
}

template<typename InitializationTag, typename ...Args>
bool object::_create_value(InitializationTag t_tag, type t_type, Args&&... t_args)
{
	if (!_allocate(t_type))
	{
		return false;
	}

	if (!m_type.create(_get_data(), t_tag, std::forward<Args>(t_args)...))
	{
		_deallocate();
		return false;
	}

	return true;
}

template<typename InitializationTag>
bool object::_create_reference(InitializationTag, type t_type, value_traits t_traits, void* t_object)
{
	if (!m_type.is_valid() && t_object && t_type.is_object())
	{
		m_storage.pointer_data = t_object;
		m_traits = t_traits | value_trait::is_reference;
		m_type = t_type;
		m_type.up();
		return true;
	}
	return false;
}

void object::_copy_from(object const& t_other)
{
	if (!t_other.is_empty())
	{
		if (t_other.is_reference())
		{
			// Clone the reference itself.
			m_storage.pointer_data = t_other.m_storage.pointer_data;
			m_type = t_other.m_type;
			m_traits = t_other.m_traits;
			m_type.up();
		}
		else if (!t_other.is_volatile()) // Only references can be volatile so this should not happen.
		{
			// Create a copy.
			create(copy_initialization, t_other.m_type, t_other._get_data());
		}
	}
}

void object::_move_from(object&& t_other)
{
	// If the object is not stored in local storage, then we "steal" the pointer instead of invoking the move constructor, even if the object's value is not a reference.
	if (t_other.is_local())
	{
		KM_RTTI_ASSERT(!t_other.is_volatile(), "Found km::rtti::object with unexpected local volatile value!");
		if (!is_uninitialized())
		{
			// Move construct this object.
			KM_RTTI_ASSERT(
				t_other.m_type.create(&m_storage.local_data, move_initialization, &t_other.m_storage.local_data),
				"Failed to move km::rtti::object with local value of type '" KM_FMT_STRING_VIEW "'!",
				KM_FMTARG_STRING_VIEW(t_other.m_type.get_name())
			);

			// Destroy the other object.
			KM_RTTI_ASSERT(
				t_other.m_type.destroy(&t_other.m_storage.local_data),
				"Failed to destroy km::rtti::object with local value of type '" KM_FMT_STRING_VIEW "'!",
				KM_FMTARG_STRING_VIEW(t_other.m_type.get_name())
			);
		}
		else
		{
			// Copy the content of the local storage as raw memory, since there's no object.
			std::memcpy(&m_storage.local_data, &t_other.m_storage.local_data, m_type.get_size());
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
