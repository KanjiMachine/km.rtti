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
		destroy();
		_copy_from(t_other);
	}

	return *this;
}

object& object::operator=(object&& t_other)
{
	if (this != &t_other)
	{
		destroy();
		_move_from(std::move(t_other));
	}

	return *this;
}

bool object::create(default_initialization_tag, type t_type)
{
	if (is_empty() && t_type.is_destructible() && t_type.is_default_constructible())
	{
		return _create_value(default_initialization, t_type);
	}
	return false;
}

bool object::create(value_initialization_tag, type t_type)
{
	if (is_empty() && t_type.is_destructible() && t_type.is_default_constructible())
	{
		return _create_value(value_initialization, t_type);
	}
	return false;
}

bool object::create(copy_initialization_tag, type t_type, object const& t_other)
{
	if (is_empty() && t_type.is_destructible() && t_type.is_copy_constructible())
	{
		object const other_object = t_other.cast(cvr_type::const_lvalue_reference(t_type));
		void const* const other_value = other_object.get_raw_const_pointer();
		if (other_value)
		{
			return _create_value(copy_initialization, t_type, other_value);
		}
	}
	return false;
}

bool object::create(copy_initialization_tag, type t_type, void const* t_other)
{
	if (is_empty() && t_other && t_type.is_destructible() && t_type.is_copy_constructible())
	{
		return _create_value(copy_initialization, t_type, t_other);
	}
	return false;
}

bool object::create(move_initialization_tag, type t_type, object const& t_other)
{
	if (is_empty() && t_type.is_destructible() && t_type.is_move_constructible())
	{
		object const other_object = t_other.cast(cvr_type::rvalue_reference(t_type));
		void* const other_value = other_object.get_raw_pointer();
		if (other_value)
		{
			return _create_value(move_initialization, t_type, other_value);
		}
	}
	return false;
}

bool object::create(move_initialization_tag, type t_type, void* t_other)
{
	if (is_empty() && t_other && t_type.is_destructible() && t_type.is_move_constructible())
	{
		return _create_value(move_initialization, t_type, t_other);
	}
	return false;
}

bool object::create(custom_initialization_tag, type t_type, span<object const> t_args)
{
	if (is_empty() && t_type.is_destructible())
	{
		// Find a constructor function that accepts the given arguments.
		std::vector<cvr_type> argument_types;
		argument_types.reserve(t_args.get_size());
		std::transform(
			t_args.cbegin(),
			t_args.cend(),
			std::back_inserter(argument_types),
			[](object const& t_object) { return t_object.get_cvr_type(); }
		);

		return m_type
			.find_constructor(to_span(argument_types), lookup_option::actual_arguments | lookup_option::default_arguments)
			.invoke(t_args, *this);
	}
	return false;
}

bool object::create(reference_initialization_tag, type t_type, void* t_object)
{
	return _create_reference(t_type, value_trait::none, t_object);
}

bool object::create(reference_initialization_tag, cvr_type t_type, void* t_object)
{
	return _create_reference(
		t_type.get_unqualified_type(),
		(value_trait::is_const * t_type.is_const()) | (value_trait::is_volatile * t_type.is_volatile()),
		t_object
	);
}

bool object::create(const_reference_initialization_tag, type t_type, void const* t_object)
{
	return _create_reference(t_type, value_trait::is_const, const_cast<void*>(t_object));
}

bool object::create(const_reference_initialization_tag, cvr_type t_type, void const* t_object)
{
	return _create_reference(
		t_type.get_unqualified_type(),
		value_trait::is_const | (value_trait::is_volatile * t_type.is_volatile()),
		const_cast<void*>(t_object)
	);
}

bool object::create(volatile_reference_initialization_tag, type t_type, void volatile* t_object)
{
	return _create_reference(t_type, value_trait::is_volatile, const_cast<void*>(t_object));
}

bool object::create(volatile_reference_initialization_tag, cvr_type t_type, void volatile* t_object)
{
	return _create_reference(
		t_type.get_unqualified_type(),
		(value_trait::is_const * t_type.is_const()) | value_trait::is_volatile,
		const_cast<void*>(t_object)
	);
}

bool object::create(const_volatile_reference_initialization_tag, type t_type, void const volatile* t_object)
{
	return _create_reference(t_type, value_trait::is_const | value_trait::is_volatile, const_cast<void*>(t_object));
}

bool object::create(const_volatile_reference_initialization_tag, cvr_type t_type, void const volatile* t_object)
{
	return _create_reference(
		t_type.get_unqualified_type(),
		value_trait::is_const | value_trait::is_volatile,
		const_cast<void*>(t_object)
	);
}

bool object::create(no_initialization_tag, type t_type)
{
	if (is_empty() && t_type.is_destructible())
	{
		if (_allocate(t_type))
		{
			m_traits.add(value_trait::uninitialized);
			return true;
		}
	}
	return false;
}

bool object::destroy()
{
	if (!is_empty())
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

bool object::assign(copy_initialization_tag, object const& t_other) const
{
	if (m_type.is_copy_assignable())
	{
		void* const this_value = get_raw_pointer();
		if (this_value)
		{
			object const other_object = t_other.cast(cvr_type::const_lvalue_reference(m_type));
			void const* const other_value = other_object.get_raw_const_pointer();
			if (other_value)
			{
				return m_type.assign(this_value, copy_initialization, other_value);
			}
		}
	}
	return false;
}

bool object::assign(copy_initialization_tag, void const* t_other) const
{
	if (m_type.is_copy_assignable() && t_other)
	{
		void* const this_value = get_raw_pointer();
		if (this_value)
		{
			return m_type.assign(this_value, copy_initialization, t_other);
		}
	}
	return false;
}

bool object::assign(move_initialization_tag, object const& t_other) const
{
	if (m_type.is_move_assignable())
	{
		void* const this_value = get_raw_pointer();
		if (this_value)
		{
			object const other_object = t_other.cast(cvr_type::rvalue_reference(m_type));
			void* const other_value = other_object.get_raw_pointer();
			if (other_value)
			{
				return m_type.assign(this_value, move_initialization, other_value);
			}
		}
	}
	return false;
}

object object::copy() const
{
	object result;
	if (!is_volatile())
	{
		result.create(copy_initialization, m_type, _get_data());
	}
	return result;
}

object object::move() const
{
	object result;
	if (!is_const() && !is_volatile())
	{
		result.create(move_initialization, m_type, _get_data());
	}
	return result;
}

object object::reference() const
{
	object reference;
	reference.create(
		reference_initialization,
		cvr_type{ m_type, is_const(), is_volatile() },
		_get_data()
	);
	return reference;
}

object object::const_reference() const
{
	object reference;
	reference.create(
		const_reference_initialization,
		cvr_type{ m_type, true, is_volatile() },
		_get_data()
	);
	return reference;
}

object object::volatile_reference() const
{
	object reference;
	reference.create(
		volatile_reference_initialization,
		cvr_type{ m_type, is_const(), true },
		_get_data()
	);
	return reference;
}

object object::const_volatile_reference() const
{
	object reference;
	reference.create(const_volatile_reference_initialization, m_type, _get_data());
	return reference;
}

object object::upcast(cvr_type t_type) const
{
	object result;
	if (
		!is_empty() &&
		(t_type.is_const() || !is_const()) &&
		(t_type.is_volatile() || !is_volatile())
	)
	{
		type const unqualified_type = t_type.get_unqualified_type();
		void* const data = m_type.upcast(unqualified_type, _get_data());
		if (data)
		{
			result.create(reference_initialization, t_type, data);
		}
	}
	return result;
}

object object::convert(cvr_type t_type) const
{
	// The 'convert' algorithm:
	// - Target type is volatile non-reference type:
	//     Conversion fails, because RTTI objects cannot hold volatile values.
	// - Target type is non-reference type and it's the same as the object type, bar cv-qualifiers:
	//     Return a copy (it will fail for volatile values).
	// - Target type is a non-const lvalue reference type:
	//     Try with a conversion operator that converts to the target type.
	// - Every other target type:
	//     Try with a converting constructor that accepts target type; if none is found, then try with a conversion operator that converts to the target type.
	// The cv-qualifiers of t_type are applied to the result, regardless of whether it's a value or reference.

	if (!is_empty() && (!t_type.is_volatile() || t_type.is_reference()))
	{
		// Helper function that performs the conversion.
		auto const do_convert =
			[this](cvr_type const& t_type) -> object
			{
				if (!t_type.is_reference() && (m_type == t_type.get_unqualified_type()))
				{
					return copy();
				}

				if (t_type.is_const() || !t_type.is_lvalue_reference())
				{
					function const converter = t_type.get_unqualified_type().find_converting_constructor(get_cvr_type());
					if (converter.is_valid())
					{
						object result;
						if (converter.invoke({ this, 1 }, result))
						{
							return result;
						}
						return {};
					}
				}

				lookup_options const options =
					(lookup_option::const_this * is_const()) |
					(lookup_option::volatile_this * is_volatile());
				function const converter = m_type.find_conversion_operator(t_type, options);
				if (converter.is_valid())
				{
					object result;
					if (converter.invoke(*this, {}, result))
					{
						if (result.is_reference() && !t_type.is_reference())
						{
							// Force return by value.
							result = result.copy();
						}
						return result;
					}
					return {};
				}

				return {};
			};

		object result = do_convert(t_type);
		if (t_type.is_const())
		{
			result.set_const();
		}
		if (t_type.is_volatile())
		{
			result.set_volatile();
		}
		return result;
	}
	return {};
}

object object::cast(cvr_type t_type) const
{
	// The 'cast' algorithm:
	// - Target type is volatile non-reference type:
	//     Volatile values cannot be stored in RTTI objects, so the cast fails.
	// - Target type is non-reference type and unqualified target type == object type:
	//     If the object type is copy-constructible, then copy; else, move.
	//       cast() is used for converting function arguments to the formal argument type,
	//       and there's no equivalent operation in km.rtti for std::move(), so move for
	//       non-copy-constructible values is necessary in order to be able to pass such
	//       arguments by value.
	// - Target type is a reference type:
	//     Try with upcast first; if it fails, then convert.
	// - Target type is a non-reference type, and unqualified target type != object type:
	//     Convert.

	if (t_type.is_reference() || !t_type.is_volatile())
	{
		if (!t_type.is_reference() && (m_type == t_type.get_unqualified_type()))
		{
			object result;
			if (m_type.is_copy_constructible())
			{
				result = copy();
			}
			else
			{
				result = move();
			}
			if (t_type.is_const())
			{
				result.set_const();
			}
			return result;
		}

		if (t_type.is_reference())
		{
			object result;
			result = upcast(t_type);
			if (!result.is_empty())
			{
				return result;
			}
		}

		return convert(t_type);
	}

	return {};
}

bool object::can_cast(cvr_type t_type) const
{
	// RTTI objects have an additional restriction that they cannot be casted to volatile non-reference types, because it's not supported.
	return (t_type.is_reference() || !t_type.is_volatile()) && get_cvr_type().can_cast(t_type);
}

object object::dereference() const
{
	object result;
	if (!is_empty())
	{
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
			result.create(reference_initialization, m_type.get_pointee_type(), const_cast<void*>(pointee));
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
			[](object const& t_object) { return t_object.get_cvr_type(); }
		);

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
	if (!is_empty())
	{
		m_traits.add(value_trait::is_const);
	}
}

void object::set_volatile()
{
	// 'is_reference()' implies '!is_empty()'.
	if (is_reference())
	{
		m_traits.add(value_trait::is_volatile);
	}
}

void object::set_initialized()
{
	m_traits.remove(value_trait::uninitialized);
}

void* object::get_raw_pointer() const
{
	if (!m_traits.has_any(value_trait::is_const | value_trait::is_volatile))
	{
		return _get_data();
	}
	return nullptr;
}

void const* object::get_raw_const_pointer() const
{
	if (!is_volatile())
	{
		return _get_data();
	}
	return nullptr;
}

void volatile* object::get_raw_volatile_pointer() const
{
	if (!is_const())
	{
		return _get_data();
	}
	return nullptr;
}

void const volatile* object::get_raw_const_volatile_pointer() const
{
	return _get_data();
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
	if (_allocate(t_type))
	{
		if (m_type.create(_get_data(), t_tag, std::forward<Args>(t_args)...))
		{
			return true;
		}
		_deallocate();
	}
	return false;
}

bool object::_create_reference(type t_type, value_traits t_reference_traits, void* t_object)
{
	if (is_empty() && t_object && t_type.is_object())
	{
		m_storage.pointer_data = t_object;
		m_traits = t_reference_traits | value_trait::is_reference;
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
		else
		{
			// Create a copy.
			create(copy_initialization, t_other.m_type, t_other.get_raw_const_pointer());
		}
	}
}

void object::_move_from(object&& t_other)
{
	// If the object is not stored in local storage, then we "steal" the pointer instead of invoking the move constructor, even if the object's value is not a reference.
	if (t_other.is_local())
	{
		if (!t_other.is_uninitialized())
		{
			// Move construct this object.
			[[maybe_unused]] bool const move_succeeded = t_other.m_type.create(&m_storage.local_data, move_initialization, &t_other.m_storage.local_data);
			KM_RTTI_ASSERT(
				move_succeeded,
				"Failed to move km::rtti::object with local value of type '" KM_FMT_STRING_VIEW "'!",
				KM_FMTARG_STRING_VIEW(t_other.m_type.get_name())
			);

			// Destroy the other object.
			[[maybe_unused]] bool const destroy_succeeded = t_other.m_type.destroy(&t_other.m_storage.local_data);
			KM_RTTI_ASSERT(
				destroy_succeeded,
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
