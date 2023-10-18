//!
//! @file   km/rtti/info/operations.h
//! @author KanjiMachine
//! @brief  Signature of the operations available for types.
//!

#pragma once

// C++
#include <cstddef>

// km.common
#include <km/span.h>

namespace km::rtti
{
class type;
}

namespace km::rtti::info
{
class function_info;
class type_info;
class variable_info;
}

//! @brief Namespace containing the signature of the operations available for types.
namespace km::rtti::operations
{

//! @brief Signature of a type's allocator function.
//! @param t_info The type info object.
//! @param t_size The amount of memory to allocate, in bytes.
//! @param t_alignment The minimum memory alignment requested.
//! @return A pointer to the allocated memory block.
using allocator = void*(*)(info::type_info const& t_info, std::size_t t_size, std::size_t t_alignment);

//! @brief Signature of a type's deallocator function.
//! @param t_info The type info object.
//! @param t_data Pointer to the memory block to free.
//! @param t_size The size of the memory block to free, in bytes.
//! @param t_alignment The minimum memory alignment that was requested during allocation.
using deallocator = void(*)(info::type_info const& t_info, void* t_data, std::size_t t_size, std::size_t t_alignment);

//! @brief Signature of a type's default constructor function.
//! @param t_info The type info object.
//! @param t_data The memory where the object must be initialized.
//! @param t_value_initialize If true, then value initialization should be performed instead of default initialization.
using default_constructor = void(*)(info::type_info const& t_info, void* t_data, bool t_value_initialize);

//! @brief Signature of a type's copy constructor function.
//! @param t_info The type info object.
//! @param t_data The memory where the object must be initialized.
//! @param t_other_object The object from which copy initialization should be performed.
using copy_constructor = void(*)(info::type_info const& t_info, void* t_data, void const* t_other_object);

//! @brief Signature of a type's move constructor function.
//! @param t_info The type info object.
//! @param t_data The memory where the object must be initialized.
//! @param t_other_object The object from which move initialization should be performed.
using move_constructor = void(*)(info::type_info const& t_info, void* t_data, void* t_other_object);

//! @brief Signature of a type's destructor function.
//! @param t_info The type info object.
//! @param t_object The object to cleanup.
using destructor = void(*)(info::type_info const& t_info, void* t_object);

//! @brief Signature of a type's copy assignment operator function.
//! @param t_info The type info object.
//! @param t_object The object to assign to.
//! @param t_other_object The object from which copy assignment should be performed.
using copy_assignment_operator = void(*)(info::type_info const& t_info, void* t_object, void const* t_other_object);

//! @brief Signature of a type's move assignment operator function.
//! @param t_info The type info object.
//! @param t_object The object to assign to.
//! @param t_other_object The object from which move assignment should be performed.
using move_assignment_operator = void(*)(info::type_info const& t_info, void* t_object, void* t_other_object);

//! @brief Enum describing which enumerator property to retrieve in a GetEnumeratorProperties function.
//! It also determines the return parameter's actual type.
enum class enum_property
{
	//! Retrieve the amount of enumerators.
	//! The parameter t_index must be ignored.
	//! The return parameter is  of type std::size_t.
	count,
	//! Retrieve the value of the enumerator at t_index.
	//! The return parameter is of type T (the enum type).
	value,
	//! Retrieve the name of the enumerator at t_index.
	//! The return parameter is of type km::const_string_view.
	name
};

//! @brief Signature of a function that gives access to enumerator-specific properties for an enum type.
//! @param t_info The type info object.
//! @param t_property Which property to get. It affects the return parameter's actual type and whether t_index is meaningful or not.
//! @param t_index The index of the enumerator to access. Whether this parameter is relevant or not depends on t_property.
//! @param t_out The ret urn parameter where the result must be written; it's a valid pointer to an existing object whose type depends on t_property.
//! @return True if the function was able to set the return parameter successfully, false otherwise.
//! @see enum_property.
using enumerator_properties = bool(*)(info::type_info const& t_info, enum_property t_property, std::size_t t_index, void* t_out);

//! @brief Signature of a function that performs pointer dereferencing akin to the built-in operator*.
//! A pointer to the actual pointer value is passed either as t_pointer or t_volatile_pointer, depending on whether the pointer itself is volatile or not.
//! @param t_info The type info object.
//! @param t_pointer Pointer to the pointer object; if it's nullptr, then t_volatile_pointer must be used.
//! @param t_volatile_pointer Pointer to the volatile pointer object; it must be used ONLY if t_pointer is nullptr.
//! @return A pointer to the dereferenced object on success; nullptr otherwise.
using dereference_operator = void const volatile*(*)(info::type_info const& t_info, void const* t_pointer, void const volatile* t_volatile_pointer);

//! @brief Signature of a function that performs upcasting or downcasting of an object pointer.
//! @param t_info The type info object.
//! @param t_base_type The base's type.
//! @param t_downcast If false, then an upcast should be performed (derived -> base); if true, then a downcast should be performed (base -> derived).
//! @param t_object The object pointer to cast. If t_upcast is true then it's a pointer to derived type (t_info), otherwise a pointer to base type (t_base_type).
//! @return A valid pointer if the cast was successful; nullptr otherwise.
using type_cast = void const volatile*(*)(info::type_info const& t_info, type t_base_type, bool t_downcast, void const volatile* t_object);

//! @brief Signature of a function that performs a variable access.
//! @param t_info The variable info object.
//! @param t_this The 'this' object for non-static member variables; nullptr in any other case.
//! @return A pointer to the member variable on success; nullptr otherwise.
using variable_access = void const volatile*(*)(info::variable_info const& t_info, void const volatile* t_this);

//! @brief Signature of a proxy function that executes a function with the given arguments.
//! @param t_info The function info object.
//! @param t_return_value Memory to be initialized with the return value of the function when the function returns by value; if the function returns by reference, then it's nullptr and it must not be used.
//! @param t_this The 'this' object for non-static member functions; nullptr in any other case.
//! @param t_arguments The function's actual arguments.
//! @return A pointer to the return value on success; nullptr otherwise.
using function_invoke = void const volatile*(*)(info::function_info const& t_info, void* t_return_value, void* t_this, span<void* const> t_arguments);

}
