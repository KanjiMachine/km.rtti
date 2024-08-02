//!
//! \file   details/function_invocation.inl
//! \author KanjiMachine
//! \brief  Function invocation helpers.
//!

#pragma once

#include "function_invocation.h"

// C++
#include <array>
#include <vector>

// km.common
#include <km/traits.h>
#include <km/span_utils.h>

#include "object.h"
#include "type.h"
#include "info/formal_argument_info.h"
#include "info/function_info.h"

namespace km::rtti::function_helpers
{

//! \brief Compute the range of actual arguments number that is valid for a given RTTI function.
//! \param t_function The RTTI function.
//! \return A pair containing the minimum and maximum number of actual arguments allowed.
static std::pair<std::size_t, std::size_t> _get_actual_arguments_number_range(info::function_info const& t_function)
{
	std::size_t min_arguments_count = 0;
	std::size_t const arguments_count = t_function.get_formal_arguments().size();
	for (min_arguments_count = arguments_count; min_arguments_count > 0; --min_arguments_count)
	{
		info::formal_argument_info const& argument = *(t_function.get_formal_arguments()[min_arguments_count - 1].data);
		if (argument.get_default_value().is_empty())
		{
			// This is the last formal argument that doesn't have a default value.
			// This means that all the arguments up to this point must be provided by the caller.
			break;
		}
	}
	return { min_arguments_count, arguments_count };
}

//! \brief Resize the raw and materialized arguments vector in order to fit the needs of a specific RTTI function.
//! \param t_raw_arguments The raw argument pointers vector to resize.
//! \param t_materialized_arguments The materialized values vector to resize.
//! \param t_function The RTTI function that will be invoked.
static void _resize_arguments_vectors(
	std::vector<void*>& t_raw_arguments,
	std::vector<object>& t_materialized_values,
	info::function_info const& t_function
)
{
	// Determine how many arguments MIGHT require temporary materialization due to copy or conversion.
	std::size_t const formal_arguments_count = t_function.get_formal_arguments().size();
	std::size_t materialized_values_count = 0;
	for (auto const& [ formal_argument, _ ] : t_function.get_formal_arguments())
	{
		cvr_type const formal_argument_type = formal_argument->get_type();
		// In C++, temporary values cannot bind to non-const lvalue references.
		// In the context of RTTI function calls, it means that we cannot materialize temporary values.
		if (formal_argument_type.is_const() || !formal_argument_type.is_lvalue_reference())
		{
			++materialized_values_count;
		}
	}

	t_raw_arguments.resize(formal_arguments_count);
	t_materialized_values.resize(materialized_values_count);
}

//! \brief Prepare the arguments for the actual function invocation.
//! \details This function generates the raw argument pointers (pointers to values of the same type as the corresponding formal argument) to pass to invoke_raw().
//! If false is returned, then the RTTI function cannot be invoked.
//! \param t_raw_arguments Span to fill with raw argument pointers; it must be big enough to fit all of them.
//! \param t_materialized_arguments Span to fill with the temporary values materialized during the actual-to-formal-argument conversion process; it must be big enough to fit all the values that might be materialized (at most as many as the formal arguments).
//! \param t_function The RTTI function that will be invoked.
//! \param t_arguments Span containing the actual arguments; if it's smaller than the number of formal arguments, then the default values will be used for the remaining arguments.
//! \return true if all the arguments (including default values) can be bound to their corresponding formal argument; false otherwise.
static bool _prepare_arguments(
	span<void*> t_raw_arguments,
	span<object> t_materialized_values,
	info::function_info const& t_function,
	span<object const> t_arguments
)
{
	std::size_t materialized_value_index = 0;
	std::size_t const actual_arguments_count = t_arguments.get_size();
	std::size_t const formal_arguments_count = t_function.get_formal_arguments().size();
	for (std::size_t i = 0; i < formal_arguments_count; ++i)
	{
		info::formal_argument_info const& formal_argument = *(t_function.get_formal_arguments()[i].data);
		object const& actual_argument = (i < actual_arguments_count) ? t_arguments[i] : formal_argument.get_default_value();
		object converted_argument = actual_argument.cast(formal_argument.get_type());
		if (converted_argument.is_reference())
		{
			// No temporary value has been materialized.
			t_raw_arguments[i] = const_cast<void*>(converted_argument.get_raw_const_volatile_pointer());
		}
		else if (!converted_argument.is_empty())
		{
			// Conversion to formal argument materialized a temporary value.
			// We need to keep it until the function call ends.
			object& materialized_value = t_materialized_values[materialized_value_index++];
			materialized_value = std::move(converted_argument);
			t_raw_arguments[i] = const_cast<void*>(materialized_value.get_raw_const_volatile_pointer());
		}
		else
		{
			// Conversion from actual argument to formal argument failed; the function cannot be called.
			return false;
		}
	}

	// All the arguments have been converted successfully.
	return true;
}

inline object_return_value::object_return_value(object& t_object, cvr_type t_type) :
	m_object{ t_object },
	m_type{ t_type },
	m_destroy_on_destructor{ true }
{
	// The object might be non-empty.
	m_object.destroy();
}

inline object_return_value::~object_return_value()
{
	if (m_destroy_on_destructor)
	{
		m_object.destroy();
	}
}

inline void* object_return_value::get_pointer() const
{
	return m_object.get_raw_pointer();
}

inline bool object_return_value::init_as_reference(void* t_value)
{
	m_destroy_on_destructor = !m_object.create(reference_initialization, m_type, t_value);
	return !m_destroy_on_destructor;
}

inline bool object_return_value::init_as_value()
{
	if (!m_object.is_empty())
	{
		return false;
	}

	m_destroy_on_destructor = true;
	return m_object.create(no_initialization, m_type.get_unqualified_type());
}

inline void object_return_value::finalize_value()
{
	m_destroy_on_destructor = false;
	m_object.set_initialized();
	// Fix constness now.
	if (m_type.is_const())
	{
		m_object.set_const();
	}
}

inline non_allocating_return_value::non_allocating_return_value(void* t_value) :
	m_value{ t_value }
{
}

inline void* non_allocating_return_value::get_pointer() const
{
	return m_value;
}

inline bool non_allocating_return_value::init_as_reference(void* t_value)
{
	// m_value is actually a pointer to a pointer.
	*static_cast<void**>(m_value) = t_value;
	return true;
}

inline bool non_allocating_return_value::init_as_value()
{
	return true;
}

inline void non_allocating_return_value::finalize_value()
{
}

template<typename ReturnValueStorage>
static bool invoke(info::function_info const& t_function, ReturnValueStorage&& t_return_value, void* t_this, span<object const> t_arguments)
{
	{
		std::size_t const actual_arguments_count = t_arguments.get_size();
		auto const [min_number, max_number] = _get_actual_arguments_number_range(t_function);
		if ((actual_arguments_count < min_number) || (actual_arguments_count > max_number))
		{
			// Too many or too few arguments for this function call; early out.
			return false;
		}
	}

#if KM_RTTI_FUNCTION_LOW_ARGUMENT_COUNT_INVOKE_OPTIMIZATION
	// The purpose of this function is to optimize function calls by avoiding dynamic allocations when possible.
	// For function calls with 4 or less arguments we use std::array<> to store everything in the stack (the object's
	// values might still be stored in the heap, but that's something we can't change). In case of 5 or more arguments
	// we fall back to dynamic std::vector<>.
	// The price we pay for this is:
	// - At compile time: an increased executable size due to the multiple template instances (although it shouldn't be a big problem);
	// - At run time: higher stack memory usage due to the arrays (the main reason why we should limit this optimization to very small values).
	switch (t_function.get_formal_arguments().size())
	{
	case 0:
	{
		// Function call without arguments.
		return invoke_raw(t_function, std::forward<ReturnValueStorage>(t_return_value), t_this, {});
	}
	case 1:
	{
		// Function call with 1 argument.
		std::array<void*, 1> arguments;
		std::array<object, 1> materialized_values;
		if (_prepare_arguments(to_span(arguments), to_span(materialized_values), t_function, t_arguments))
		{
			return invoke_raw(t_function, std::forward<ReturnValueStorage>(t_return_value), t_this, to_span(arguments));
		}
	}

	case 2:
	{
		// Function call with 2 arguments.
		std::array<void*, 2> arguments;
		std::array<object, 2> materialized_values;
		if (_prepare_arguments(to_span(arguments), to_span(materialized_values), t_function, t_arguments))
		{
			return invoke_raw(t_function, std::forward<ReturnValueStorage>(t_return_value), t_this, to_span(arguments));
		}
	}

	case 3:
	{
		// Function call with 3 arguments.
		std::array<void*, 3> arguments;
		std::array<object, 3> materialized_values;
		if (_prepare_arguments(to_span(arguments), to_span(materialized_values), t_function, t_arguments))
		{
			return invoke_raw(t_function, std::forward<ReturnValueStorage>(t_return_value), t_this, to_span(arguments));
		}
	}

	case 4:
	{
		// Function call with 4 arguments.
		std::array<void*, 4> arguments;
		std::array<object, 4> materialized_values;
		if (_prepare_arguments(to_span(arguments), to_span(materialized_values), t_function, t_arguments))
		{
			return invoke_raw(t_function, std::forward<ReturnValueStorage>(t_return_value), t_this, to_span(arguments));
		}
	}

	default:
#endif
		// Use dynamic arrays to store arguments and temporary materialized values.
		std::vector<void*> arguments;
		std::vector<object> materialized_values;
		_resize_arguments_vectors(arguments, materialized_values, t_function);
		if (_prepare_arguments(to_span(arguments), to_span(materialized_values), t_function, t_arguments))
		{
			return invoke_raw(t_function, std::forward<ReturnValueStorage>(t_return_value), t_this, to_span(arguments));
		}
#if KM_RTTI_FUNCTION_LOW_ARGUMENT_COUNT_INVOKE_OPTIMIZATION
		break;
	}
#endif

	return false;
}

template<typename ReturnValueStorage>
static bool invoke_raw(info::function_info const& t_function, ReturnValueStorage&& t_return_value, void* t_this, span<void* const> t_arguments)
{
	// How we call the function proxy depends on whether the function returns by value or reference.
	if (t_function.get_return_type().get_unqualified_type().is_void())
	{
		// Function has no return value.
		t_function.get_invoke_proxy()(t_function, nullptr, t_this, t_arguments);
		return true;
	}

	if (t_function.get_return_type().is_reference())
	{
		// Function returns by reference.
		void const volatile* const result_reference = t_function.get_invoke_proxy()(t_function, nullptr, t_this, t_arguments);
		if (result_reference)
		{
			// Function call succeeded.
			return t_return_value.init_as_reference(const_cast<void*>(result_reference));
		}
	}
	else
	{
		// Function returns by value.
		if (t_return_value.init_as_value() && t_function.get_invoke_proxy()(t_function, t_return_value.get_pointer(), t_this, t_arguments))
		{
			// Function call succeeded.
			t_return_value.finalize_value();
			return true;
		}
	}

	// Function call failed.
	return false;
}

}
