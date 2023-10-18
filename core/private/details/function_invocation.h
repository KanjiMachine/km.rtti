//!
//! @file   details/function_invocation.h
//! @author KanjiMachine
//! @brief  Function invocation helpers.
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
class type_info;
}

namespace km::rtti::function_helpers
{

namespace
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

//! @brief Implementation of the "Return Value Storage" concept that uses an object.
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
	//! @brief The object that will receive the function's return value.
	object& m_object;

	//! @brief The type that the object will have once initialized.
	cvr_type m_type;

	//! @brief If true, then the object will be destroyed when the destructor of this class is called.
	//! This happens in case of failed function invocation.
	bool m_destroy_on_destructor;
};

//! @brief Implementation of the "Return Value Storage" concept that uses an allocated memory block.
class allocating_return_value
{
public:
	allocating_return_value(info::type_info const& t_type_info);
	~allocating_return_value();

	void* get_pointer() const;
	bool init_as_reference(void* t_value);
	bool init_as_value();
	void finalize_value();

private:
	//! @brief Pointer to the allocated memory block or to the referenced object.
	void* m_value;

	//! @brief Type of the return value.
	//! The type info is used to allocated an appropriate memory block that will store the return value.
	info::type_info const& m_type_info;

	//! @brief If true, then the memory block previously allocated needs to be deallocated when the destructor of this class is called.
	//! This happens in case of failed function invocation.
	bool m_deallocate_on_destructor;
};

}

//! @brief Invoke a function.
//! @param t_function_info The function to invoke.
//! @param t_return_value object that will store the return value of the function; different types store the return value differently.
//! @param t_this The 'this' object.
//! @param t_arguments span of arguments to pass to the function.
//! @return true if the function was invoked successfully; false otherwise.
template<typename ReturnValueStorage>
static bool invoke(info::function_info const& t_function_info, ReturnValueStorage&& t_return_value, void* t_this, span<object const> t_arguments);

}

#include "function_invocation.inl"
