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
#include "details/function_invocation.h"
#include "info/type_info.h"

namespace km::rtti
{

object::object() noexcept :
	m_type{},
	m_traits{ value_trait::none }
{
	m_storage.pointer_data = nullptr;
}

object::object(object&& t_other) noexcept :
	object{}
{
	_move_from(std::move(t_other));
}

object::~object()
{
	destroy();
}

object& object::operator=(object&& t_other) noexcept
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

bool object::create(copy_initialization_tag, type t_type, object const& t_object)
{
	if (is_empty() && t_type.is_destructible() && t_type.is_copy_constructible())
	{
		object const other_object = t_object.cast(cvr_type::const_lvalue_reference(t_type));
		void const* const other_value = other_object.get_raw_const_pointer();
		if (other_value)
		{
			return _create_value(copy_initialization, t_type, other_value);
		}
	}
	return false;
}

bool object::create(copy_initialization_tag, type t_type, void const* t_value)
{
	if (is_empty() && t_value && t_type.is_destructible() && t_type.is_copy_constructible())
	{
		return _create_value(copy_initialization, t_type, t_value);
	}
	return false;
}

bool object::create(move_initialization_tag, type t_type, object const& t_object)
{
	if (is_empty() && t_type.is_destructible() && t_type.is_move_constructible())
	{
		object const other_object = t_object.cast(cvr_type::rvalue_reference(t_type));
		void* const other_value = other_object.get_raw_pointer();
		if (other_value)
		{
			return _create_value(move_initialization, t_type, other_value);
		}
	}
	return false;
}

bool object::create(move_initialization_tag, type t_type, void* t_value)
{
	if (is_empty() && t_value && t_type.is_destructible() && t_type.is_move_constructible())
	{
		return _create_value(move_initialization, t_type, t_value);
	}
	return false;
}

bool object::create(custom_initialization_tag, type t_type, span<object const> t_arguments)
{
	if (is_empty() && t_type.is_destructible())
	{
		// Find a constructor function that accepts the given arguments.
		std::vector<cvr_type> arguments_types;
		arguments_types.reserve(t_arguments.get_size());
		std::transform(
			t_arguments.cbegin(),
			t_arguments.cend(),
			std::back_inserter(arguments_types),
			[](object const& t_object) { return t_object.get_cvr_type(); }
		);

		lookup_options constexpr options = lookup_option::actual_arguments | lookup_option::default_arguments;
		function const constructor = t_type.find_constructor(to_span(arguments_types), options);
		if (constructor.is_invocable() && _allocate(t_type))
		{
			bool const invoke_successful = function_helpers::invoke(
				*constructor.m_info,
				function_helpers::non_allocating_return_value{ _get_data() },
				nullptr,
				t_arguments
			);
			if (invoke_successful)
			{
				return true;
			}
			_deallocate();
		}
	}
	return false;
}

bool object::create(reference_initialization_tag, type t_type, void* t_value) noexcept
{
	return _create_reference(t_type, value_trait::none, t_value);
}

bool object::create(reference_initialization_tag, cvr_type t_type, void* t_value) noexcept
{
	return _create_reference(
		t_type.get_unqualified_type(),
		(value_trait::is_const * t_type.is_const()) | (value_trait::is_volatile * t_type.is_volatile()),
		t_value
	);
}

bool object::create(const_reference_initialization_tag, type t_type, void const* t_value) noexcept
{
	return _create_reference(t_type, value_trait::is_const, const_cast<void*>(t_value));
}

bool object::create(const_reference_initialization_tag, cvr_type t_type, void const* t_value) noexcept
{
	return _create_reference(
		t_type.get_unqualified_type(),
		value_trait::is_const | (value_trait::is_volatile * t_type.is_volatile()),
		const_cast<void*>(t_value)
	);
}

bool object::create(volatile_reference_initialization_tag, type t_type, void volatile* t_value) noexcept
{
	return _create_reference(t_type, value_trait::is_volatile, const_cast<void*>(t_value));
}

bool object::create(volatile_reference_initialization_tag, cvr_type t_type, void volatile* t_value) noexcept
{
	return _create_reference(
		t_type.get_unqualified_type(),
		(value_trait::is_const * t_type.is_const()) | value_trait::is_volatile,
		const_cast<void*>(t_value)
	);
}

bool object::create(const_volatile_reference_initialization_tag, type t_type, void const volatile* t_value) noexcept
{
	return _create_reference(t_type, value_trait::is_const | value_trait::is_volatile, const_cast<void*>(t_value));
}

bool object::create(const_volatile_reference_initialization_tag, cvr_type t_type, void const volatile* t_value) noexcept
{
	return _create_reference(
		t_type.get_unqualified_type(),
		value_trait::is_const | value_trait::is_volatile,
		const_cast<void*>(t_value)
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

bool object::destroy() noexcept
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
			if (!_is_uninitialized())
			{
				m_type.destroy(_get_data());
			}
			_deallocate();
		}
		return true;
	}
	return false;
}

bool object::assign(copy_initialization_tag, object const& t_object) const
{
	if (m_type.is_copy_assignable())
	{
		void* const this_value = get_raw_pointer();
		if (this_value)
		{
			object const other_object = t_object.cast(cvr_type::const_lvalue_reference(m_type));
			void const* const other_value = other_object.get_raw_const_pointer();
			if (other_value)
			{
				return m_type.assign(this_value, copy_initialization, other_value);
			}
		}
	}
	return false;
}

bool object::assign(copy_initialization_tag, void const* t_value) const
{
	if (m_type.is_copy_assignable() && t_value)
	{
		void* const this_value = get_raw_pointer();
		if (this_value)
		{
			return m_type.assign(this_value, copy_initialization, t_value);
		}
	}
	return false;
}

bool object::assign(move_initialization_tag, object const& t_object) const
{
	if (m_type.is_move_assignable())
	{
		void* const this_value = get_raw_pointer();
		if (this_value)
		{
			object const other_object = t_object.cast(cvr_type::rvalue_reference(m_type));
			void* const other_value = other_object.get_raw_pointer();
			if (other_value)
			{
				return m_type.assign(this_value, move_initialization, other_value);
			}
		}
	}
	return false;
}

bool object::assign(move_initialization_tag, void* t_value) const noexcept
{
	if (m_type.is_move_assignable() && t_value)
	{
		void* const this_value = get_raw_pointer();
		if (this_value)
		{
			return m_type.assign(this_value, move_initialization, t_value);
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

object object::reference() const noexcept
{
	object reference;
	reference.create(
		reference_initialization,
		cvr_type{ m_type, is_const(), is_volatile() },
		_get_data()
	);
	return reference;
}

object object::const_reference() const noexcept
{
	object reference;
	reference.create(
		const_reference_initialization,
		cvr_type{ m_type, true, is_volatile() },
		_get_data()
	);
	return reference;
}

object object::volatile_reference() const noexcept
{
	object reference;
	reference.create(
		volatile_reference_initialization,
		cvr_type{ m_type, is_const(), true },
		_get_data()
	);
	return reference;
}

object object::const_volatile_reference() const noexcept
{
	object reference;
	reference.create(const_volatile_reference_initialization, m_type, _get_data());
	return reference;
}

object object::upcast(cvr_type t_type) const
{
	object result;
	if (!is_empty() && (t_type.is_reference() || !t_type.is_volatile()))
	{
		if (m_type == t_type.get_unqualified_type())
		{
			result = _self_cast(t_type, true);
		}
		else
		{
			result = _upcast(t_type);
		}
	}
	return result;
}

object object::convert(cvr_type t_type) const
{
	object result;
	if (!is_empty() && (t_type.is_reference() || !t_type.is_volatile()))
	{
		if (m_type == t_type.get_unqualified_type())
		{
			result = _self_cast(t_type, true);
		}
		else
		{
			result = _convert(t_type);
		}
	}
	return result;
}

object object::cast(cvr_type t_type) const
{
	// This logic block must stay in sync with 'cvr_type::can_cast()'.
	object result;
	if (!is_empty() && (t_type.is_reference() || !t_type.is_volatile()))
	{
		if (m_type == t_type.get_unqualified_type())
		{
			result = _self_cast(t_type, false);
		}
		else
		{
			result = _upcast(t_type);
			if (result.is_empty())
			{
				result = _convert(t_type);
			}
		}
	}
	return result;
}

//! @brief Cast this object to its own type, but with potentially different cvr-qualifiers.
//! If the target type is non-reference, then a copy or a move will be performed.
//! Precondition: The object is non-empty, the target type is not volatile non-reference, and the unqualified target type is the same as the object type.
//! @param t_qualifiers The target type.
//! @param t_dont_move If true, then copy will be attempted even when a move should be preferred.
//! @return A (potentially cvr-qualified) object on success; an empty object otherwise.
object object::_self_cast(cvr_type t_qualifiers, bool t_dont_move) const
{
	// This logic block must stay in sync with 'cvr_type::can_cast()'.
	object result;
	if (t_qualifiers.is_reference())
	{
		if ((t_qualifiers.is_const() || !is_const()) && (t_qualifiers.is_volatile() || !is_volatile()))
		{
			result.create(reference_initialization, t_qualifiers, _get_data());
		}
	}
	else if (!is_volatile())
	{
		if (t_dont_move || m_type.is_copy_constructible())
		{
			result.create(copy_initialization, m_type, _get_data());
		}
		else if (!is_const())
		{
			result.create(move_initialization, m_type, _get_data());
		}

		if (t_qualifiers.is_const())
		{
			result.set_const();
		}
	}
	return result;
}

//! @brief Perform upcasting of this object's value to one of its base classes.
//! If the target type is non-reference, then a copy will be performed.
//! Precondition: The object is non-empty, and the target type is not volatile non-reference.
//! @param t_type The target type.
//! @return A (potentially cvr-qualified) object on success; an empty object otherwise.
object object::_upcast(cvr_type t_type) const
{
	// This logic block must stay in sync with 'cvr_type::can_cast()'.
	object result;
	if (!is_volatile())
	{
		if (t_type.is_reference())
		{
			if (t_type.is_const() || !is_const())
			{
				void const* const data = m_type.upcast(t_type.get_unqualified_type(), const_cast<void const*>(_get_data()));
				if (data)
				{
					result.create(reference_initialization, t_type, const_cast<void*>(data));
				}
			}
		}
		else
		{
			type const unqualified_type = t_type.get_unqualified_type();
			void const* const data = m_type.upcast(unqualified_type, const_cast<void const*>(_get_data()));
			if (data)
			{
				// This is called "object slicing" (because we are copying a sub-object and not the entire actual object).
				// In general it should be avoided, but it's not "illegal".
				result.create(copy_initialization, unqualified_type, data);
				if (t_type.is_const())
				{
					result.set_const();
				}
			}
		}
	}
	return result;
}

//! @brief Perform conversion of this object's value by invoking either a suitable converting constructor or a suitable conversion operator.
//! If the target type is reference, then the conversion might return either a reference or a value, depending on the chosen conversion function.
//! If the target type is non-reference, then the conversion ensures that a value is returned; if a conversion operator that yields a reference is used, then a copy is performed to produce the result.
//! Precondition: The object is non-empty, and the target type is not volatile non-reference.
//! @param t_type The target type.
//! @return A (potentially cvr-qualified) object on success; an empty object otherwise.
object object::_convert(cvr_type t_type) const
{
	// This logic block must stay in sync with 'cvr_type::can_cast()'.
	object result;
	if (t_type.is_const() || !t_type.is_lvalue_reference())
	{
		// Non-const lvalue reference target type doesn't allow values to be materialized, so we can't use a converting constructor.
		function const converter = t_type.get_unqualified_type().find_converting_constructor(get_cvr_type());
		if (converter.is_valid())
		{
			if (!converter.invoke({ this, 1 }, result))
			{
				// Explicit destroy brings the object to a known state.
				result.destroy();
			}
		}
	}

	if (result.is_empty())
	{
		lookup_options const options =
			(lookup_option::const_this * is_const()) |
			(lookup_option::volatile_this * is_volatile());
		function const converter = m_type.find_conversion_operator(t_type, options);
		if (converter.is_valid())
		{
			if (converter.invoke(*this, {}, result))
			{
				if (result.is_reference() && !t_type.is_reference())
				{
					// Force return by value.
					result = result.copy();
				}
			}
			else
			{
				// Explicit destroy brings the object to a known state.
				result.destroy();
			}
		}
	}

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

bool object::can_cast(cvr_type t_type) const
{
	return get_cvr_type().can_cast(t_type);
}

object object::dereference() const
{
	object result;
	if (!is_empty())
	{
		void const volatile* const pointee = m_type.dereference_const_volatile(_get_data());
		if (pointee)
		{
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
		std::vector<cvr_type> arguments_types;
		arguments_types.reserve(t_arguments.get_size());
		std::transform(
			t_arguments.cbegin(),
			t_arguments.cend(),
			std::back_inserter(arguments_types),
			[](object const& t_object) { return t_object.get_cvr_type(); }
		);

		lookup_options const options =
			lookup_option::base_classes |
			lookup_option::actual_arguments |
			lookup_option::default_arguments |
			(lookup_option::const_this * is_const()) |
			(lookup_option::volatile_this * is_volatile());

		return m_type
			.find_function(t_member_function_name, to_span(arguments_types), options)
			.invoke(*this, t_arguments, t_return_value);
	}

	return false;
}

void object::set_const() noexcept
{
	if (!is_empty())
	{
		m_traits.add(value_trait::is_const);
	}
}

void object::set_volatile() noexcept
{
	// 'is_reference()' implies '!is_empty()'.
	if (is_reference())
	{
		m_traits.add(value_trait::is_volatile);
	}
}

void object::set_initialized() noexcept
{
	m_traits.remove(value_trait::uninitialized);
}

void* object::get_raw_pointer() const noexcept
{
	if (!m_traits.has_any(value_trait::is_const | value_trait::is_volatile))
	{
		return _get_data();
	}
	return nullptr;
}

void const* object::get_raw_const_pointer() const noexcept
{
	if (!is_volatile())
	{
		return _get_data();
	}
	return nullptr;
}

void volatile* object::get_raw_volatile_pointer() const noexcept
{
	if (!is_const())
	{
		return _get_data();
	}
	return nullptr;
}

void const volatile* object::get_raw_const_volatile_pointer() const noexcept
{
	return _get_data();
}

void* object::_get_data() const noexcept
{
	if (_is_local())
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
	if constexpr (has_local_storage())
	{
		if ((t_type.m_info->get_traits() & (info::type_trait::can_use_object_local_storage | info::type_trait::dont_use_object_local_storage)) == info::type_trait::can_use_object_local_storage)
		{
			m_traits.add(value_trait::local);
			m_type = t_type;
			m_type.up();
			return true;
		}
	}

	// Allocate memory for the object.
	m_storage.pointer_data = t_type.allocate();
	if (m_storage.pointer_data)
	{
		m_type = t_type;
		m_type.up();
		return true;
	}
	return false;
}

void object::_deallocate() noexcept
{
	if (!_is_local())
	{
		m_type.deallocate(m_storage.pointer_data);
		m_storage.pointer_data = nullptr;
	}
	m_type.down();
	m_type = {};
	m_traits = value_trait::none;
}

template<typename InitializationTag, typename ...Args>
bool object::_create_value(InitializationTag, type t_type, Args&&... t_arguments)
{
	if (_allocate(t_type))
	{
		if (m_type.create(_get_data(), InitializationTag{}, std::forward<Args>(t_arguments)...))
		{
			return true;
		}
		_deallocate();
	}
	return false;
}

bool object::_create_reference(type t_type, value_traits t_reference_traits, void* t_value) noexcept
{
	if (is_empty() && t_value && t_type.is_object())
	{
		m_storage.pointer_data = t_value;
		m_traits = t_reference_traits | value_trait::is_reference;
		m_type = t_type;
		m_type.up();
		return true;
	}
	return false;
}

void object::_move_from(object&& t_other) noexcept
{
	// If the object is not stored in local storage, then we "steal" the pointer instead of invoking the move constructor, even if the object's value is not a reference.
	if (t_other._is_local())
	{
		if (!t_other._is_uninitialized())
		{
			// Move construct this object.
			[[maybe_unused]] bool const move_succeeded = t_other.m_type.create(&m_storage.local_data, move_initialization, &t_other.m_storage.local_data);
			KM_RTTI_ASSERT_NOEXCEPT(
				move_succeeded,
				"Failed to move km::rtti::object with local value of type '" KM_FMT_STRING_VIEW "'!",
				KM_FMTARG_STRING_VIEW(t_other.m_type.get_name())
			);

			// Destroy the other object.
			[[maybe_unused]] bool const destroy_succeeded = t_other.m_type.destroy(&t_other.m_storage.local_data);
			KM_RTTI_ASSERT_NOEXCEPT(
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
