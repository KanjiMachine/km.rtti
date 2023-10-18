//!
//! @file   details/function_invocation.inl
//! @author KanjiMachine
//! @brief  Function invocation helpers.
//!

#pragma once

#include "function_invocation.h"

// C++
#include <array>
#include <vector>

// km.common
#include <km/traits.h>
#include <km/span_utils.h>

#include "allocation.h"
#include "assert.h"
#include "object.h"
#include "type.h"
#include "info/formal_argument_info.h"
#include "info/function_info.h"
#include "info/type_info.h"

namespace km::rtti::function_helpers
{

namespace
{

//! @brief Wrapper around a container type that abstracts away some operations on it.
//! Specializations of this class must provide the following 2 member functions:
//! - void reserve(std::size_t t_count);
//!     Reserve space in the container for the given amount of elements.
//!     Some containers (e.g. std::array) don't support this operation because they have a fixed size.
//! - element& emplace_back();
//!     Emplace a new element in the container and return a non-const reference to it.
//!     element is the type of the container's elements.
	template<typename T>
class container_operations
{
	static_assert(traits::static_error_v<T, T>, "km::rtti::function_helpers::container_operations must be specialized in order to be used.");
};

//! @brief Specialization of container_operations for std::array.
template<typename T, std::size_t Size>
class container_operations<std::array<T, Size>>
{
public:
	using element = T;
	using array = std::array<T, Size>;

public:
	explicit container_operations(array& t_array) :
		m_array{ t_array },
		m_current_index{ 0 }
	{
	}

	void reserve(std::size_t /*t_count*/)
	{
		// No op for arrays.
	}

	element& emplace_back()
	{
		return m_array[m_current_index++];
	}

private:
	array& m_array;
	std::size_t m_current_index;
};

//! @brief Specialization of container_operations for std::vector.
template<typename T, typename Allocator>
class container_operations<std::vector<T, Allocator>>
{
public:
	using element = T;
	using vector = std::vector<T, Allocator>;

public:
	explicit container_operations(vector& t_vector) :
		m_vector{ t_vector }
	{
	}

	void reserve(std::size_t t_count)
	{
		m_vector.reserve(t_count);
	}

	element& emplace_back()
	{
		m_vector.emplace_back();
		return m_vector.back();
	}

private:
	vector& m_vector;
};

//! @brief Convert the actual arguments to match the formal arguments types.
//! @param t_out_arguments Container that will store the converted arguments as void*.
//! @param t_out_arguments_passed_by_value Container that will store arguments passed by value as object (arguments passed by value must to be copied).
//! @param t_function_info The function info that will be invoked.
//! @param t_actual_arguments The actual arguments that will be passed to the function.
//! @return true if the actual arguments are compatible with the function signature and the function can be invoked; false otherwise.
template<typename OutVector, typename ValuesVector>
bool _get_arguments_span(OutVector& t_out_arguments, ValuesVector& t_out_arguments_passed_by_value, info::function_info const& t_function_info, span<object const> t_actual_arguments)
{
	// No need for SFINAE here.
	static_assert(std::is_same_v<void*, typename OutVector::value_type>, "t_out_arguments must contain elements of type 'void*'.");
	static_assert(std::is_same_v<object, typename ValuesVector::value_type>, "t_out_arguments_passed_by_value must contain elements of type 'object'.");

	std::size_t const formal_arguments_count = t_function_info.get_formal_arguments().size();
	std::size_t const actual_arguments_count = t_actual_arguments.get_size();
	if (actual_arguments_count > formal_arguments_count)
	{
		// Too many arguments for this function call.
		return false;
	}

	container_operations<OutVector> out_arguments{ t_out_arguments };
	container_operations<ValuesVector> out_arguments_passed_by_value{ t_out_arguments_passed_by_value };

	// Reserve space for output arguments if supported by the container type.
	out_arguments.reserve(formal_arguments_count);
	for (std::size_t i = 0; i < formal_arguments_count; ++i)
	{
		info::formal_argument_info const* const argument_info = t_function_info.get_formal_arguments()[i].data.get();
		KM_RTTI_ASSERT(argument_info);

		cvr_type const formal_argument_type = argument_info->get_type();
		if (!formal_argument_type.is_valid())
		{
			// Formal argument type is invalid.
			return false;
		}
		type const formal_argument_unqualified_type = formal_argument_type.get_unqualified_type();

		// Use the default value if there's no actual value for this formal argument.
		object const& argument_value = (i < actual_arguments_count) ? t_actual_arguments[i] : argument_info->get_default_value();
		if (argument_value.is_empty())
		{
			// Not enough arguments for this function call.
			return false;
		}

		void* argument = nullptr;
		if (formal_argument_type.is_reference())
		{
			// Argument passed by reference.
			if (formal_argument_type.is_const())
			{
				argument = const_cast<void*>(argument_value.cast_const(formal_argument_unqualified_type));
			}
			else
			{
				// The object must be non-const too.
				argument = argument_value.cast(formal_argument_unqualified_type);
			}
		}
		else
		{
			// Argument passed by value.
			// Create a copy of the object and pass the copy to the function.
			void const* const value_to_copy = argument_value.cast_const(formal_argument_unqualified_type);
			if (value_to_copy == nullptr)
			{
				// Not compatible.
				return false;
			}

			object& argument_by_value = out_arguments_passed_by_value.emplace_back();
			argument_by_value.create(copy_initialization, formal_argument_unqualified_type, value_to_copy);
			argument = argument_by_value.cast(formal_argument_unqualified_type);
		}

		if (argument == nullptr)
		{
			// Argument not compatible.
			return false;
		}

		// The argument is compatible.
		out_arguments.emplace_back() = argument;
	}

	return true;
}

//! @brief Call the function with the given (type-erased) arguments.
//! @param t_info The function to invoke.
//! @param t_return_value A "Return Value Storage" that will store the function's return value.
//! @param t_this The object acting as 'this'.
//! @param t_arguments Span of type-erased arguments.
//! @return true if the function call succeeded; false otherwise.
template<typename ReturnValueStorage>
bool _invoke(info::function_info const& t_info, ReturnValueStorage&& t_return_value, void* t_this, span<void* const> t_arguments)
{
	// How we call the function proxy depends on whether the function returns by value or reference.
	if (t_info.get_return_type().get_unqualified_type().is_void())
	{
		// Function has no return value.
		t_info.get_invoke_proxy()(t_info, nullptr, t_this, t_arguments);
		return true;
	}
	else if (t_info.get_return_type().is_lvalue_reference())
	{
		// Function returns by reference.
		void const volatile* const result_reference = t_info.get_invoke_proxy()(t_info, nullptr, t_this, t_arguments);
		if (result_reference)
		{
			// Function call succeeded.
			return t_return_value.init_as_reference(const_cast<void*>(result_reference));
		}
	}
	else
	{
		// Function returns by value.
		if (t_return_value.init_as_value() && t_info.get_invoke_proxy()(t_info, t_return_value.get_pointer(), t_this, t_arguments))
		{
			// Function call succeeded.
			t_return_value.finalize_value();
			return true;
		}
	}

	// Function call failed.
	return false;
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
	return m_object.cast(m_type.get_unqualified_type());
}

inline bool object_return_value::init_as_reference(void* t_value)
{
	if (m_type.is_const())
	{
		m_destroy_on_destructor = !m_object.create(const_reference_initialization, m_type.get_unqualified_type(), t_value);
	}
	else
	{
		m_destroy_on_destructor = !m_object.create(reference_initialization, m_type.get_unqualified_type(), t_value);
	}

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

inline allocating_return_value::allocating_return_value(info::type_info const& t_typeInfo) :
	m_value{},
	m_type_info{ t_typeInfo },
	m_deallocate_on_destructor{ true }
{
}

inline allocating_return_value::~allocating_return_value()
{
	if (m_value && m_deallocate_on_destructor)
	{
		type_helpers::deallocate(m_type_info, m_value);
	}
}

inline void* allocating_return_value::get_pointer() const
{
	return m_value;
}

inline bool allocating_return_value::init_as_reference(void* t_value)
{
	if (m_value)
	{
		return false;
	}

	m_value = t_value;
	m_deallocate_on_destructor = false;
	return true;
}

inline bool allocating_return_value::init_as_value()
{
	if (m_value)
	{
		return false;
	}

	m_value = type_helpers::allocate(m_type_info);
	m_deallocate_on_destructor = true;
	return (m_value != nullptr);
}

inline void allocating_return_value::finalize_value()
{
	m_deallocate_on_destructor = false;
}

}

template<typename ReturnValueStorage>
bool invoke(info::function_info const& t_function_info, ReturnValueStorage&& t_return_value, void* t_this, span<object const> t_arguments)
{
#if KM_RTTI_FUNCTION_LOW_ARGUMENT_COUNT_INVOKE_OPTIMIZATION
	// The purpose of this function is to optimize function calls by avoiding dynamic allocations when possible.
	// For function calls with 4 or less arguments we use std::array<> to store everything in the stack (the object's
	// values might still be stored in the heap, but that's something we can't change). In case of 5 or more arguments
	// we fall back to dynamic std::vector<>.
	// The price we pay for this is:
	// - At compile time: an increased executable size due to the multiple template instances (although it shouldn't be a big problem);
	// - At run time: higher stack memory usage due to the arrays (the main reason why we should limit this optimization to very small values).
	switch (t_function_info.get_formal_arguments().size())
	{
	case 1:
	{
		// Function call with 1 argument.
		std::array<void*, 1> arguments;
		std::array<object, 1> arguments_by_value;
		if (_get_arguments_span(arguments, arguments_by_value, t_function_info, t_arguments))
		{
			// The actual arguments are compatible with the formal arguments.
			return _invoke(t_function_info, std::forward<ReturnValueStorage>(t_return_value), t_this, to_span(arguments));
		}
	}

	case 2:
	{
		// Function call with 2 arguments.
		std::array<void*, 2> arguments;
		std::array<object, 2> arguments_by_value;
		if (_get_arguments_span(arguments, arguments_by_value, t_function_info, t_arguments))
		{
			// The actual arguments are compatible with the formal arguments.
			return _invoke(t_function_info, std::forward<ReturnValueStorage>(t_return_value), t_this, to_span(arguments));
		}
	}

	case 3:
	{
		// Function call with 3 arguments.
		std::array<void*, 3> arguments;
		std::array<object, 3> arguments_by_value;
		if (_get_arguments_span(arguments, arguments_by_value, t_function_info, t_arguments))
		{
			// The actual arguments are compatible with the formal arguments.
			return _invoke(t_function_info, std::forward<ReturnValueStorage>(t_return_value), t_this, to_span(arguments));
		}
	}

	case 4:
	{
		// Function call with 4 arguments.
		std::array<void*, 4> arguments;
		std::array<object, 4> arguments_by_value;
		if (_get_arguments_span(arguments, arguments_by_value, t_function_info, t_arguments))
		{
			// The actual arguments are compatible with the formal arguments.
			return _invoke(t_function_info, std::forward<ReturnValueStorage>(t_return_value), t_this, to_span(arguments));
		}
	}

	default:
		// Function call with 5 or more arguments, or no arguments at all.
#endif
		// We use dynamically allocated vectors to store arguments and copies for pass-by-value.
		std::vector<void*> arguments;
		std::vector<object> arguments_by_value;
		if (_get_arguments_span(arguments, arguments_by_value, t_function_info, t_arguments))
		{
			// The actual arguments are compatible with the formal arguments.
			return _invoke(t_function_info, std::forward<ReturnValueStorage>(t_return_value), t_this, to_span(arguments));
		}
#if KM_RTTI_FUNCTION_LOW_ARGUMENT_COUNT_INVOKE_OPTIMIZATION
		break;
	}
#endif

	return false;
}

}
