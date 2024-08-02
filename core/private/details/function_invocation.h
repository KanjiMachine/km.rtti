//!
//! \file   details/function_invocation.h
//! \author KanjiMachine
//! \brief  Function invocation helpers.
//!

#pragma once

// C++
#include <memory>

// km.common
#include <km/span.h>

#include "type.h"

namespace km::rtti
{
class object;
}

namespace km::rtti::info
{
class function_info;
}

namespace km::rtti::function_helpers
{

// The function invoke() accepts a "Return Value Storage" argument (template parameter ReturnValueStorage).
// This type determines how the function's return value is stored.
// Any class that implements the "Return Value Storage" concept must provide the following member functions:
// - void* get_pointer() const;
//     Return a pointer to the memory block that will be initialized with the function's return value.
//     This method will be called after init_as_value() has been called successfully.
// - bool init_as_reference(void* t_value);
//     Initialize the return value as a "reference", using the given pointer.
// - bool init_as_value();
//     Initialize the return value as a "value"; the class is responsible to allocate appropriate storage.
// - void finalize_value();
//     Called after the function has been invoked successfully; it tells the return value class that the value has been initialized.

//! \brief Implementation of the "Return Value Storage" concept that uses an object.
class object_return_value
{
public:
	object_return_value(object& t_object, cvr_type t_type);
	~object_return_value();

	void* get_pointer() const;
	bool init_as_reference(void* t_value);
	bool init_as_value();
	void finalize_value();

private:
	//! \brief The object that will receive the function's return value.
	object& m_object;

	//! \brief The type that the object will have once initialized.
	cvr_type m_type;

	//! \brief If true, then the object will be destroyed when the destructor of this class is called.
	//! This happens in case of failed function invocation.
	bool m_destroy_on_destructor;
};

//! \brief Implementation of the "Return Value Storage" concept that uses a pre-allocated memory block.
//! \note It requires the function to return-by-value.
class non_allocating_return_value
{
public:
	non_allocating_return_value(void* t_value);

	void* get_pointer() const;
	bool init_as_reference(void* t_value);
	bool init_as_value();
	void finalize_value();

private:
	//! \brief Pointer to the pre-allocated memory block.
	void* m_value;
};

//! \brief Call an invocable function using the given arguments.
//! \param t_function The RTTI function to invoke; it's assumed to be invocable.
//! \param t_return_value A "Return Value Storage" that will store the function's return value.
//! \param t_this The 'this' object for member method invocation; it's assumed to be valid if t_function is a member function.
//! \param t_arguments Span containing the function's actual arguments; if there's not enough arguments, then default values for the remaining arguments will be used, if possible.
//! \return true if the function call succeeded; false otherwise.
template<typename ReturnValueStorage>
static bool invoke(info::function_info const& t_function, ReturnValueStorage&& t_return_value, void* t_this, span<object const> t_arguments);

//! \brief Call an invocable function using the given arguments.
//! \param t_function The RTTI function to invoke; it's assumed to be invocable.
//! \param t_return_value A "Return Value Storage" that will store the function's return value.
//! \param t_this The 'this' object for member method invocation; it's assumed to be valid if t_function is a member function.
//! \param t_arguments Span of valid raw pointers, one for each formal argument (use of default values is not allowed); the pointed values are assumed to be of the same type as the corresponding formal argument.
//! \return true if the function call succeeded; false otherwise.
template<typename ReturnValueStorage>
static bool invoke_raw(info::function_info const& t_function, ReturnValueStorage&& t_return_value, void* t_this, span<void* const> t_arguments);

}

#include "function_invocation.inl"
