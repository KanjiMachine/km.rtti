//!
//! \file   km/rtti/type.h
//! \author KanjiMachine
//! \brief  Lightweight reference to a type info object and with a safer API.
//!

#pragma once

// C++
#include <functional>
#include <vector>

// km.common
#include <km/bit_mask.h>
#include <km/hashing/functions.h>
#include <km/hashing/fnv1a.h>
#include <km/signal.h>
#include <km/span.h>
#include <km/string_view.h>
#include <km/traits.h>
#include <km/uuid.h>

#include "tags.h"

namespace km::rtti
{
class cvr_type;
class function;
class object;
class registry;
class variable;
}

namespace km::rtti::info
{
class type_info;
}

namespace km::rtti
{

//! \brief Flags that affect the lookup process for member functions within the 'type::find...()' family of functions.
enum class lookup_option
{
	//! \brief No special behavior.
	none = 0,
	//! \brief Also search into base classes, recursively (only for class types).
	base_classes = bit(0),
	//! \brief Treat the arguments types list as actual arguments types.
	//! \details Type cast check (with cvr_type::can_cast()) is performed when matching the function signature.
	//! If it's not set, then the types are considered as formal arguments types, thus requiring an exact signature match.
	//! Always keep in mind that lookup by actual arguments is _a lot_ slower than lookup by formal arguments because of cast compatibility checks.
	actual_arguments = bit(1),
	//! \brief Allow use of default argument values when matching the signature.
	default_arguments = bit(2),
	//! \brief Ignore non-static functions that can't be invoked on a const 'this'.
	const_this = bit(3),
	//! \brief Ignore non-static functions that can't be invoked on a volatile 'this'.
	volatile_this = bit(4)
};
KM_DEFINE_BIT_MASK_TYPE(lookup_options, (lookup_option))

//! \brief RTTI type identifier.
//! \details It's a lightweight reference to the underlying type info object, and it provides a safe, read-only API to access the information stored within.
class type
{
	friend class object;

public:
	//! \brief Create a type identifier.
	//! \param t_info The type info object that the identifier refers to.
	KM_RTTI_API type(info::type_info* t_info = nullptr) noexcept;

	type(type const&) noexcept = default;
	KM_RTTI_API type(type&&) noexcept;
	~type() noexcept = default;

	//! \brief Create an invalid identifier.
	//! \return An invalid identifier.
	static type invalid() noexcept { return {}; }

	//! \brief Check whether this identifier is valid or not.
	//! \return true if it's valid; false otherwise.
	bool is_valid() const noexcept { return m_info != nullptr; }

	//! \brief Check whether this identifier represents a void type or not.
	//! \return true if it represents a void type; false otherwise.
	KM_RTTI_API bool is_void() const noexcept;

	//! \brief Check whether this identifier represents an arithmethic type or not.
	//! \return true if it represents an arithmethic type; false otherwise.
	KM_RTTI_API bool is_arithmetic() const noexcept;

	//! \brief Check whether this identifier represents a pointer type or not.
	//! \return true if it represents a pointer type; false otherwise.
	KM_RTTI_API bool is_pointer() const noexcept;

	//! \brief Check whether this identifier represents a pointer-to-object type or not.
	//! \return true if it represents a pointer-to-object type; false otherwise.
	KM_RTTI_API bool is_object_pointer() const noexcept;

	//! \brief Check whether this identifier represents a pointer-to-function type or not.
	//! \return true if it represents a pointer-to-function type; false otherwise.
	KM_RTTI_API bool is_function_pointer() const noexcept;

	//! \brief Check whether this identifier represents an enumeration type or not.
	//! \return true if it represents an enumeration type; false otherwise.
	KM_RTTI_API bool is_enum() const noexcept;

	//! \brief Check whether this identifier represents a class or struct type or not.
	//! \return true if it represents a class or struct type; false otherwise.
	KM_RTTI_API bool is_class() const noexcept;

	//! \brief Check whether this identifier represents an union type or not.
	//! \return true if it represents an union type; false otherwise.
	KM_RTTI_API bool is_union() const noexcept;

	//! \brief Check whether this identifier represents a function type or not.
	//! \return true if it represents a function type; false otherwise.
	KM_RTTI_API bool is_function() const noexcept;

	//! \brief Check whether this identifier represents an array type or not.
	//! \return true if it represents an array type; false otherwise.
	KM_RTTI_API bool is_array() const noexcept;

	//! \brief Check whether this identifier represents a bounded array type or not.
	//! \note Bounded array types always have size > 0.
	//! \return true if it represents a bounded array type; false otherwise.
	KM_RTTI_API bool is_bounded_array() const noexcept;

	//! \brief Check whether this identifier represents an unbounded array type or not.
	//! \note Unbounded array types always have a size of 0.
	//! \return true if it represents an unbounded array type; false otherwise.
	KM_RTTI_API bool is_unbounded_array() const noexcept;

	//! \brief Check whether this identifier represents a pointer-to-member type or not.
	//! \return true if it represents a pointer-to-member type; false otherwise.
	KM_RTTI_API bool is_member_pointer() const noexcept;

	//! \brief Check whether this identifier represents a pointer-to-member-object type or not.
	//! \return true if it represents a pointer-to-member-object type; false otherwise.
	KM_RTTI_API bool is_member_object_pointer() const noexcept;

	//! \brief Check whether this identifier represents a pointer-to-member-function type or not.
	//! \return true if it represents a pointer-to-member-function type; false otherwise.
	KM_RTTI_API bool is_member_function_pointer() const noexcept;

	//! \brief Check whether this identifier represents an object type or not.
	//! \note Object types have non-zero size and alignment, and they can be stored in RTTI objects.
	//! Contrary to C++, unbounded array types are not considered object types because their size is 0.
	//! \return true if it represents an object type; false otherwise.
	KM_RTTI_API bool is_object() const noexcept;

	//! \brief Check whether this identifier represents an aligned type or not.
	//! \note Aligned types are object types whose size is multiple of its alignment; such types can be allocated contiguously in an array.
	//! RTTI vectors require their element type to be an aligned type.
	//! \return true if it represents an aligned type; false otherwise.
	KM_RTTI_API bool is_aligned() const noexcept;

	//! \brief Get the type's name.
	//! \return The type's name; an empty string if this is an invalid identifier.
	KM_RTTI_API const_string_view get_name() const noexcept;

	//! \brief Get the type's size.
	//! \return The type's size; 0 if this is an invalid identifier.
	KM_RTTI_API std::size_t get_size() const noexcept;

	//! \brief Get the type's alignment.
	//! \note Alignment values are guaranteed to be either 0 or a power of 2.
	//! \return The type's alignment; 0 if this is an invalid identifier.
	KM_RTTI_API std::size_t get_alignment() const noexcept;

	//! \brief Check whether this type is default-constructible.
	//! \return true if it's default constructible; false otherwise.
	KM_RTTI_API bool is_default_constructible() const noexcept;

	//! \brief Check whether this type is copy-constructible.
	//! \return true if it's copy constructible; false otherwise.
	KM_RTTI_API bool is_copy_constructible() const noexcept;

	//! \brief Check whether this type is move-constructible.
	//! \return true if it's move constructible; false otherwise.
	KM_RTTI_API bool is_move_constructible() const noexcept;

	//! \brief Check whether this type is destructible.
	//! \return true if it's destructible; false otherwise.
	KM_RTTI_API bool is_destructible() const noexcept;

	//! \brief Check whether this type is copy-assignable.
	//! \return true if it's copy assignable; false otherwise.
	KM_RTTI_API bool is_copy_assignable() const noexcept;

	//! \brief Check whether this type is move-assignable.
	//! \return true if it's move assignable; false otherwise.
	KM_RTTI_API bool is_move_assignable() const noexcept;

	//! \brief Allocate memory suitable for a single object of this type.
	//! \details This method doesn't create any object, it only allocates memory.
	//! The allocated memory must be freed later with 'deallocate()'.
	//! Allocation will fail if:
	//! - This type is not an object type.
	//! \return A pointer to an allocated memory block suitable for creating an object of this type on success; nullptr otherwise.
	KM_RTTI_API void* allocate() const;

	//! \brief Allocate memory suitable for a contiguous sequence of objects of this type.
	//! \details This method doesn't create any object, it only allocates memory.
	//! The allocated memory must be freed with 'deallocate(t_count)' by providing the same value of 't_count'.
	//! Allocation will fail if:
	//! - This type is not an object type.
	//! - This type is not an aligned type and 't_count != 1'.
	//! \param t_count How many objects to allocate memory for. Using a value of 1 is equivalent to calling the overloaded version without arguments.
	//! \return A pointer to an allocated memory block suitable for creating t_count contiguous objects of this type on success; nullptr otherwise.
	KM_RTTI_API void* allocate(std::size_t t_count) const;

	//! \brief Deallocate a memory block previously allocated with 'allocate()'.
	//! \details This method doesn't destroy any object, it only deallocates memory.
	//! Deallocation will fail if:
	//! - This type is not an object type.
	//! - The memory block is nullptr.
	//! \param t_memory_block A pointer obtained by a previous call to 'allocate()' or 'allocate(1)'.
	//! \return true on success; false otherwise.
	KM_RTTI_API bool deallocate(void* t_memory_block) const noexcept;

	//! \brief Deallocate a memory block previously allocated with 'allocate()'.
	//! \details This method doesn't destroy any object, it only deallocates memory.
	//! It's recommended to pass the same value passed to 'allocate()', although the deallocator function is allowed to ignore it.
	//! Deallocation will fail if:
	//! - This type is not an object type.
	//! - This type is not an aligned type and 't_count != 1'.
	//! - The memory block is nullptr.
	//! \param t_memory_block A pointer obtained by a previous call to 'allocate(t_count)' (or 'allocate()' if 't_count == 1').
	//! \param t_count How many objects the memory was allocated for. Using a value of 1 is equivalent to calling the overloaded version without arguments.
	//! \return true on success; false otherwise.
	KM_RTTI_API bool deallocate(void* t_memory_block, std::size_t t_count) const noexcept;

	//! \brief Create an object of this type via default initialization.
	//! \details On success, the created object MUST be destroyed later with 'destroy()'.
	//! Creation will fail if:
	//! - This type is not default-constructible.
	//! - The memory block is nullptr;
	//! \param t_memory_block Pointer to a suitable block of memory where the object will be created.
	//! \return true on success; false otherwise.
	KM_RTTI_API bool create(void* t_memory_block, default_initialization_tag) const;

	//! \brief Create an object of this type via value initialization.
	//! \details On success, the created object MUST be destroyed later with 'destroy()'.
	//! Creation will fail if:
	//! - This type is not default-constructible.
	//! - The memory block is nullptr;
	//! \param t_memory_block Pointer to a suitable block of memory where the object will be created.
	//! \return true on success; false otherwise.
	KM_RTTI_API bool create(void* t_memory_block, value_initialization_tag) const;

	//! \brief Create an object of this type via copy initialization from another value.
	//! \details On success, the created object MUST be destroyed later with 'destroy()'.
	//! Creation will fail if:
	//! - This type is not copy-constructible.
	//! - The memory block is nullptr;
	//! - The argument value is nullptr;
	//! \param t_memory_block Pointer to a suitable block of memory where the object will be created.
	//! \param t_value Pointer to an value of this type, used as argument for copy initialization.
	//! \return true on success; false otherwise.
	KM_RTTI_API bool create(void* t_memory_block, copy_initialization_tag, void const* t_value) const;

	//! \brief Create an object of this type via move initialization from another value.
	//! \details On success, the created object MUST be destroyed later with 'destroy()'.
	//! - This type is not move-constructible.
	//! - The memory block is nullptr;
	//! - The argument value is nullptr;
	//! \param t_memory_block Pointer to a suitable block of memory where the object will be created.
	//! \param t_value Pointer to an value of this type, used as argument for move initialization.
	//! \return true on success; false otherwise.
	KM_RTTI_API bool create(void* t_memory_block, move_initialization_tag, void* t_value) const noexcept;

	//! \brief Create an object of this type by invoking the provided constructor.
	//! \details On success, the created object MUST be destroyed later with 'destroy()'.
	//! Creation will fail if:
	//! - The provided function is not a constructor for this type.
	//! - The provided function is not invocable with the provided arguments.
	//! - The memory block is nullptr;
	//! \param t_memory_block Pointer to a suitable block of memory where the object will be created.
	//! \param t_constructor The constructor function to invoke.
	//! \param t_arguments Arguments to forward to the constructor function.
	//! \return true on success; false otherwise.
	KM_RTTI_API bool create(void* t_memory_block, custom_initialization_tag, function t_constructor, span<object const> t_arguments) const;

	//! \brief Destroy an object of this type previously created with 'create()'.
	//! \details It doesn't free the value's memory.
	//! Destruction will fail if:
	//! - This type is not destructible.
	//! - The argument value is nullptr.
	//! \param t_object Pointer to the object to destroy.
	//! \return true on success; false otherwise.
	KM_RTTI_API bool destroy(void* t_value) const noexcept;

	//! \brief Perform copy assignment of a value of this type from another value.
	//! \details Assignment will fail if:
	//! - Either value is nullptr.
	//! - This type is not copy-assignable.
	//! \param t_value Pointer to a value of this type to assign to.
	//! \param t_other_value Pointer to a value of this type, used as argument for copy assignment.
	//! \return true on success; false otherwise.
	KM_RTTI_API bool assign(void* t_value, copy_initialization_tag, void const* t_other_value) const;

	//! \brief Perform move assignment of a value of this type from another value.
	//! \details Assignment will fail if:
	//! - Either value is nullptr.
	//! - This type is not move-assignable.
	//! \param t_value Pointer to a value of this type to assign to.
	//! \param t_other_value Pointer to a value of this type, used as argument for move assignment.
	//! \return true on success; false otherwise.
	KM_RTTI_API bool assign(void* t_object, move_initialization_tag, void* t_other) const noexcept;

	//! \brief Get the pointee type for this pointer type.
	//! \return The pointee type if this type is a pointer type; an invalid type otherwise.
	KM_RTTI_API cvr_type get_pointee_type() const noexcept;

	//! \brief Check whether this pointer type supports dereferencing.
	//! \note Some pointer types (e.g. void*, or any pointer to function type) cannot be dereferenced.
	//! \return true if dereferencing is supported; false otherwise.
	KM_RTTI_API bool can_be_dereferenced() const noexcept;

	//! \brief Dereference a value of this pointer type.
	//! \details Dereferencing fails if:
	//! - This type is not a dereferenceable pointer type.
	//! - This type's pointee type is cv-qualified.
	//! - The argument value is nullptr.
	//! \param t_value Pointer to a value of this type to dereference (a pointer to the pointer object itself).
	//! \return A pointer to the dereferenced object on success; nullptr otherwise.
	KM_RTTI_API void* dereference(void const* t_value) const;

	//! \brief Dereference an object of this pointer type.
	//! \details Dereferencing fails if:
	//! - This type is not a dereferenceable pointer type.
	//! - This type's pointee type is volatile-qualified.
	//! - The argument value is nullptr.
	//! \param t_value Pointer to a value of this type to dereference (a pointer to the pointer object itself).
	//! \return A pointer to the dereferenced object on success; nullptr otherwise.
	KM_RTTI_API void const* dereference_const(void const* t_value) const;

	//! \brief Dereference an object of this pointer type.
	//! \details Dereferencing fails if:
	//! - This type is not a dereferenceable pointer type.
	//! - This type's pointee type is const-qualified.
	//! - The argument value is nullptr.
	//! \param t_value Pointer to a value of this type to dereference (a pointer to the pointer object itself).
	//! \return A pointer to the dereferenced object on success; nullptr otherwise.
	KM_RTTI_API void volatile* dereference_volatile(void const* t_value) const;

	//! \brief Dereference an object of this pointer type.
	//! \details Dereferencing fails if:
	//! - This type is not a dereferenceable pointer type.
	//! - The argument value is nullptr.
	//! \param t_value Pointer to a value of this type to dereference (a pointer to the pointer object itself).
	//! \return A pointer to the dereferenced object on success; nullptr otherwise.
	KM_RTTI_API void const volatile* dereference_const_volatile(void const* t_value) const;

	//! \brief Get the underlying type for this enum type.
	//! \return The underlying type if this type is an enum type; an invalid type otherwise.
	KM_RTTI_API type get_underlying_type() const noexcept;

	//! \brief Get the number of enumerators for this enum type.
	//! \return The number of enumerators if this type is an enum type; 0 otherwise.
	KM_RTTI_API std::size_t get_enumerators_count() const;

	//! \brief Get the value of the enumerator at the given index.
	//! \param t_index The enumerator's index.
	//! \return An RTTI object holding the enumerator's value on success; an empty object otherwise.
	KM_RTTI_API object get_enumerator_value(std::size_t t_index) const;

	//! \brief Get the name of the enumerator at the given index.
	//! \return A string view holding the enumerator's name on success; an empty string view otherwise.
	KM_RTTI_API const_string_view get_enumerator_name(std::size_t t_index) const;

	//! \brief Check whether this type is a base class of a given type.
	//! \param t_type The class type.
	//! \return true if this type is a base class of 't_type'; false otherwise.
	KM_RTTI_API bool is_base_of(type t_type) const noexcept;

	//! \brief Check whether this type is a class that derives from a given type.
	//! \param t_type The class type.
	//! \return true if this type is a class type that derives from 't_type'; false otherwise.
	KM_RTTI_API bool is_derived_of(type t_type) const noexcept;

	//! \brief Get the number of base classes of this class type.
	//! \return The number of base classes on success; 0 otherwise.
	KM_RTTI_API std::size_t get_base_classes_count() const noexcept;

	//! \brief Get the base class at the given index.
	//! \param t_index Index of the base class.
	//! \return The base class' type on success; an invalid type otherwise.
	KM_RTTI_API type get_base_class(std::size_t t_index) const noexcept;

	//! \brief Cast a pointer to a value of this class type to one of its base class types (upcasting).
	//! \details Upcasting fails if:
	//! - The value is nullptr;
	//! - Either this type or the target type is not a class type.
	//! - 't_direct_cast_only' is 'true', and the target type is not a direct base class of this type.
	//! - 't_direct_cast_only' is 'false', and the target type is not a base class of this type.s
	//! \param t_type The target type.
	//! \param t_object Pointer to a value of this type.
	//! \param t_direct_cast_only If true, then only direct base classes are considered.
	//! \return A pointer to the same value but of the target type on success (the pointer might be different); nullptr otherwise.
	KM_RTTI_API void* upcast(type t_type, void* t_object, bool t_direct_cast_only = false) const;
	KM_RTTI_API void const* upcast(type t_type, void const* t_object, bool t_direct_cast_only = false) const;

	//! \brief Cast a pointer to a value of this class type to one of its derived class types (downcasting).
	//! \details Downcasting fails if:
	//! - The value is nullptr;
	//! - Either this type or the target type is not a class type.
	//! - 't_direct_cast_only' is 'true', and this type is not a direct base class of the target type.
	//! - 't_direct_cast_only' is 'false', and this type is not a base class of the target type.
	//! \param t_type The target type.
	//! \param t_object Pointer to a value of this type.
	//! \param t_direct_cast_only If true, then only direct base classes are considered.
	//! \return A pointer to the same value but of the target type on success (the pointer might be different); nullptr otherwise.
	KM_RTTI_API void* downcast(type t_type, void* t_object, bool t_direct_cast_only = false) const;
	KM_RTTI_API void const* downcast(type t_type, void const* t_object, bool t_direct_cast_only = false) const;

	//! \brief Get the number of member variables.
	//! \note Base classes are ignored.
	//! \return The number of member variables on success; 0 otherwise.
	KM_RTTI_API std::size_t get_variables_count() const noexcept;

	//! \brief Get the member variable at the given index.
	//! \note Base classes are ignored.
	//! \param t_index The index of the variable.
	//! \return The member variable on success; an invalid variable otherwise.
	KM_RTTI_API variable get_variable(std::size_t t_index) const noexcept;

	//! \brief Find a member variable by name.
	//! \param t_member_variable_name The name of the member variable to look for.
	//! \param t_lookup_options Options that affect the lookup process; options except 'base_classes' are ignored.
	//! \return The first member variable with the given name on success; an invalid variable otherwise.
	KM_RTTI_API variable find_variable(const_string_view t_member_variable_name, lookup_options t_lookup_options = lookup_option::none) const;

	//! \brief Find member variables by name.
	//! \param t_member_variable_name The name of the member variables to look for.
	//! \param t_lookup_options Options that affect the lookup process; options except 'base_classes' are ignored.
	//! \return A vector containing all the member variables with the given name on success; an empty vector otherwise.
	KM_RTTI_API std::vector<variable> find_variables(const_string_view t_member_variable_name, lookup_options t_lookup_options = lookup_option::none) const;

	//! \brief Get the number of member functions.
	//! \note If this type is a class type, then base classes are ignored.
	//! \return The number of member functions on success; 0 otherwise.
	KM_RTTI_API std::size_t get_functions_count() const noexcept;

	//! \brief Get the member function at the given index.
	//! \note If this type is a class type, thne base classes are ignored.
	//! \param t_index The index of the function.
	//! \return The member function on success; an invalid function otherwise.
	KM_RTTI_API function get_function(std::size_t t_index) const noexcept;

	//! \brief Get all the constructors for this type.
	//! \note If this type is a class type, then constructors of base classes are ignored.
	//! \return A vector containing all the constructor functions for this type.
	KM_RTTI_API std::vector<function> get_constructors() const;

	//! \brief Get all the converting constructors for this type.
	//! \note If this type is a class type, then converting constructors of base classes are ignored.
	//! \return A vector containing all the converting constructor functions for this type.
	KM_RTTI_API std::vector<function> get_converting_constructors() const;

	//! \brief Get all the conversion operators for this type.
	//! \param t_lookup_options Options that affect the lookup process; options except 'base_classes' are ignored.
	//! \return A vector containing all the conversion operator functions for this type.
	KM_RTTI_API std::vector<function> get_conversion_operators(lookup_options t_lookup_options = lookup_option::none) const;

	//! \brief Find a member function by name.
	//! \param t_member_function_name The name of the member function to find.
	//! \param t_lookup_options Options that affect the lookup process; the options 'actual_arguments' and 'default_arguments' are ignored.
	//! \return The first member function with the given name on success; an invalid function otherwise.
	KM_RTTI_API function find_function(const_string_view t_member_function_name, lookup_options t_lookup_options = lookup_option::none) const;

	//! \brief Find a member function by name and arguments types.
	//! \param t_member_function_name The name of the member function to find.
	//! \param t_arguments_types The arguments types that the function must accept.
	//! \param t_lookup_options Options that affect the lookup process.
	//! \return The first member function with the given name and whose signature is compatible with the arguments types on success; an invalid function otherwise.
	KM_RTTI_API function find_function(const_string_view t_member_function_name, span<cvr_type const> t_arguments_types, lookup_options t_lookup_options = lookup_option::none) const;

	//! \brief Find member functions by name.
	//! \param t_member_function_name The name of the member functions to find.
	//! \param t_lookup_options Options that affect the lookup process; the options 'actual_arguments' and 'default_arguments' are ignored.
	//! \return A vector containing all the member functions with the given name on success; an empty vector otherwise.
	KM_RTTI_API std::vector<function> find_functions(const_string_view t_member_function_name, lookup_options t_lookup_options = lookup_option::none) const;

	//! \brief Find member functions by name and arguments types.
	//! \param t_member_function_name The name of the member functions to find.
	//! \param t_arguments_types The arguments types that the function must accept.
	//! \param t_lookup_options Options that affect the lookup process.
	//! \return A vector containing all the member functions with the given name and whose signature is compatible with the arguments types on success; an empty vector otherwise.
	KM_RTTI_API std::vector<function> find_functions(const_string_view t_member_function_name, span<cvr_type const> t_arguments_types, lookup_options t_lookup_options = lookup_option::none) const;

	//! \brief Find a constructor by arguments types.
	//! \param t_arguments_types The arguments types that the constructor function must accept.
	//! \param t_lookup_options Options that affect the lookup process; options except 'actual_arguments' and 'default_arguments' are ignored.
	//! \return The first constructor function whose signature is compatible with the arguments type list on success; an invalid function otherwise.
	KM_RTTI_API function find_constructor(span<cvr_type const> t_arguments_types, lookup_options t_lookup_options = lookup_option::none) const;

	//! \brief Find constructors by arguments types.
	//! \param t_arguments_types The arguments types that the constructor function must accept.
	//! \param t_lookup_options Options that affect the lookup process; options except 'actual_arguments' and 'default_arguments' are ignored.
	//! \return A vector containing all the constructor functions whose signature is compatible with the arguments types on success; an empty vector otherwise.
	KM_RTTI_API std::vector<function> find_constructors(span<cvr_type const> t_arguments_types, lookup_options t_lookup_options = lookup_option::none) const;

	//! \brief Find a converting constructor that converts from the given type.
	//! \param t_type The type to convert from.
	//! \param t_lookup_options Options that affect the lookup process; all the options are currently ignored.
	//! \return The first converting constructor function that converts from 't_type' on success; an invalid function otherwise.
	KM_RTTI_API function find_converting_constructor(cvr_type t_type, lookup_options t_lookup_options = lookup_option::none) const;

	//! \brief Find converting constructors that convert from the given type.
	//! \param t_type The type to convert from.
	//! \param t_lookup_options Options that affect the lookup process; all the options are currently ignored.
	//! \return A vector containing all the converting constructor functions that convert from 't_type' on success; an empty vector otherwise.
	KM_RTTI_API std::vector<function> find_converting_constructors(cvr_type t_type, lookup_options t_lookup_options = lookup_option::none) const;

	//! \brief Find a conversion operator to the given type.
	//! \param t_type The type to convert to.
	//! \param t_lookup_options Options that affect the lookup process; options except 'base_classes', 'const_this' and 'volatile_this' are ignored.
	//! \return The first conversion operator function that converts to 't_type' on success; an invalid function otherwise.
	KM_RTTI_API function find_conversion_operator(cvr_type t_type, lookup_options t_lookup_options = lookup_option::none) const;

	//! \brief Find conversion operators to the given type.
	//! \param t_type The type to convert to.
	//! \param t_lookup_options Options that affect the lookup process; options except 'base_classes', 'const_this' and 'volatile_this' are ignored.
	//! \return A vector containing all the conversion operator functions that convert to 't_type' on success; an empty vector otherwise.
	KM_RTTI_API std::vector<function> find_conversion_operators(cvr_type t_type, lookup_options t_lookup_options = lookup_option::none) const;

	//! \brief Get the return type of this function type.
	//! \return The return type if this type is a function type; an invalid type otherwise.
	KM_RTTI_API cvr_type get_return_type() const noexcept;

	//! \brief Get the arguments types of this function type.
	//! \return A span with the arguments types if this type is a function type; an empty span otherwise.
	KM_RTTI_API span<cvr_type const> get_arguments_types() const noexcept;

	//! \brief Get the element type of this array type.
	//! \return The element type if this type is an array type; an invalid type otherwise.
	KM_RTTI_API type get_array_element_type() const noexcept;

	//! \brief Get the extent (the number of elements) of this array type.
	//! \note Unbounded array types have an extent of 0.
	//! \return The extent if this type is an array type; 0 otherwise.
	KM_RTTI_API std::size_t get_array_extent() const noexcept;

	//! \brief Get the rank (the number of dimensions) of this array type.
	//! \return The rank if this type is an array type; 0 otherwise.
	KM_RTTI_API std::size_t get_array_rank() const noexcept;

	//! \brief Check whether this array type supports accessing its elements.
	//! \note Some array types (e.g. unbounded arrays) don't support this operation.
	//! \return true if element access is supported; false otherwise.
	KM_RTTI_API bool can_access_elements() const noexcept;

	//! \brief Access an array element.
	//! \details Element access fails if:
	//! - This type is not an array type that supports element access.
	//! - The value is nullptr.
	//! - The index is out of range (the extent).
	//! \param t_array Pointer to the object of this array type to access.
	//! \param t_index Index of the element to access.
	//! \return A pointer to the value at index 't_index' in the array on success; nullptr otherwise.
	KM_RTTI_API void* access_element(void* t_value, std::size_t t_index) const;
	KM_RTTI_API void const* access_element(void const* t_value, std::size_t t_index) const;
	KM_RTTI_API void volatile* access_element(void volatile* t_value, std::size_t t_index) const;
	KM_RTTI_API void const volatile* access_element(void const volatile* t_value, std::size_t t_index) const;

	//! \brief Get custom data attached to this type.
	//! \param t_uuid The UUID of the data object to retrieve.
	//! \return A const reference to the data on success; an empty object if no data with the given UUID was found.
	KM_RTTI_API object get_data(km::uuid t_uuid) const;

	//! \brief Increase the usage counter of the type info object.
	//! \warning Type info objects with non-zero usage counter cannot be safely deleted, and an error will occur if it happens.
	//! \note This operation is thread-safe.
	KM_RTTI_API void up() const noexcept;

	//! \brief Decrease the usage counter of the type info object.
	//! \warning Calling down() more times than up() is undefined behavior.
	//! \note This operation is thread-safe.
	KM_RTTI_API void down() const noexcept;

	//! \brief Compute the hash for this identifier object.
	//! \param t_hash The hash object to use.
	template<typename Hash, std::enable_if_t<hashing::traits::is_hash_v<Hash>>* = nullptr>
	void hash(Hash& t_hash) const noexcept;

	type& operator=(type const&) noexcept = default;
	KM_RTTI_API type& operator=(type&&) noexcept;
	bool operator==(type const& t_other) const noexcept { return m_info == t_other.m_info; }
	bool operator!=(type const& t_other) const noexcept { return m_info != t_other.m_info; }
	bool operator<(type const& t_other) const noexcept { return m_info < t_other.m_info; }
	bool operator<=(type const& t_other) const noexcept { return m_info <= t_other.m_info; }
	bool operator>(type const& t_other) const noexcept { return m_info > t_other.m_info; }
	bool operator>=(type const& t_other) const noexcept { return m_info >= t_other.m_info; }
	operator bool() const noexcept { return is_valid(); }

private:
	bool _upcast(void const*& t_result, type t_type, void const* t_value, bool t_direct_cast_only) const;
	bool _downcast(void const*& t_result, type t_type, void const* t_value, bool t_direct_cast_only) const;
	std::uintptr_t _access_element(std::uintptr_t t_first_element_address, std::size_t t_index) const;
	template<typename SearchResult>
	void _search_variables(SearchResult&& t_result, const_string_view t_member_variable_name, lookup_options t_lookup_options) const;
	template<typename SearchResult, typename FunctionLookupPolicy>
	void _search_functions(SearchResult&& t_result, FunctionLookupPolicy const& t_function_lookup_policy, lookup_options t_lookup_options) const;

protected:
	info::type_info* m_info;
};

//! \brief RTTI type identifier enriched with cvr-qualifiers (const, volatile, reference).
class cvr_type
{
	enum class trait : size_t
	{
		none = 0,
		is_const = bit_sz(0),
		is_volatile = bit_sz(1),
		is_reference = bit_sz(2),
		is_rvalue_reference = bit_sz(3)
	};
	KM_DEFINE_CLASS_BIT_MASK_TYPE(traits, (trait))

public:
	//! \brief Create an invalid identifier.
	KM_RTTI_API cvr_type() noexcept;

	//! \brief Create an identifier.
	//! \param t_type RTTI identifier of the unqualified type.
	//! \param t_is_const If true, then this identifier will be const-qualified.
	//! \param t_is_volatile If true, then this identifier will be volatile-qualified.
	//! \param t_is_reference If true and t_type is an object type, then this identifier will be reference-qualified (either lvalue-reference or rvalue-reference).
	//! \param t_is_rvalue_reference If true and t_is_reference is true and t_type is an object type, then this identifier will be an rvalue-reference type.
	KM_RTTI_API cvr_type(type t_type, bool t_is_const = false, bool t_is_volatile = false, bool t_is_reference = false, bool t_is_rvalue_reference = false) noexcept;

	//! \brief Create an invalid identifier.
	//! \return An invalid identifier.
	static cvr_type invalid() noexcept { return {}; }

	//! \brief Create an identifier representing a const non-volatile lvalue reference to a type.
	//! \param t_type The type.
	//! \return A const non-volatile lvalue reference type identifier on success; an invalid type otherwise.
	static cvr_type const_lvalue_reference(type t_type) noexcept { return { t_type, true, false, true }; }

	//! \brief Create an identifier representing a non-const non-volatile rvalue reference to a type.
	//! \param t_type The type.
	//! \return A non-const non-volatile rvalue reference type identifier on success; an invalid type otherwise.
	static cvr_type rvalue_reference(type t_type) noexcept { return { t_type, false, false, true, true }; }

	//! \brief Check whether this identifier is valid or not.
	//! \return true if it's valid; false otherwise.
	bool is_valid() const noexcept { return m_unqualified_type.is_valid(); }

	//! \brief Get the unqualified type identifier.
	//! \return The unqualified type identifier.
	type get_unqualified_type() const noexcept { return m_unqualified_type; }

	//! \brief Check whether this identifier is const-qualified or not.
	//! \return true if it's const-qualified; false otherwise.
	bool is_const() const noexcept { return m_traits.has_any(trait::is_const); }

	//! \brief Check whether this identifier is volatile-qualified or not.
	//! \return true if it's volatile-qualified; false otherwise.
	bool is_volatile() const noexcept { return m_traits.has_any(trait::is_volatile); }

	//! \brief Check whether this identifier is reference-qualified type or not.
	//! \return true if it's a reference type; false otherwise.
	bool is_reference() const noexcept { return m_traits.has_any(trait::is_reference); }

	//! \brief Check whether this identifier is a lvalue-reference type.
	//! \return true if it's a lvalue-reference type; false otherwise.
	bool is_lvalue_reference() const noexcept { return (m_traits & (trait::is_reference | trait::is_rvalue_reference)) == trait::is_reference; }

	//! \brief Check whether this identifier is a rvalue-reference type.
	//! \return true if it's a rvalue-reference type; false otherwise.
	bool is_rvalue_reference() const noexcept { return m_traits.has_all(trait::is_reference | trait::is_rvalue_reference); }

	//! \brief Get a copy of this identifier with the const qualifier added to it.
	//! \return *this with const qualifier.
	KM_RTTI_API [[nodiscard]] cvr_type with_const() const noexcept;

	//! \brief Get a copy of this identifier with the volatile qualifier added to it.
	//! \return *this with volatile qualifier.
	KM_RTTI_API [[nodiscard]] cvr_type with_volatile() const noexcept;

	//! \brief Get a copy of this identifier as lvalue-reference type.
	//! References to non-object types are not allowed; the returned type will be the same as the original one.
	//! \return *this as lvalue-reference type if it's an object type; *this otherwise.
	KM_RTTI_API [[nodiscard]] cvr_type with_lvalue_reference() const noexcept;

	//! \brief Get a copy of this identifier as rvalue-reference type.
	//! References to non-object types are not allowed; the returned type will be the same as the original one.
	//! \return *this as rvalue-reference type if it's an object type; *this otherwise.
	KM_RTTI_API [[nodiscard]] cvr_type with_rvalue_reference() const noexcept;

	//! \brief Get a copy of this identifier without the const qualifier added to it.
	//! \return *this without const qualifier.
	KM_RTTI_API [[nodiscard]] cvr_type without_const() const noexcept;

	//! \brief Get a copy of this identifier without the volatile qualifier added to it.
	//! \return *this without volatile qualifier.
	KM_RTTI_API [[nodiscard]] cvr_type without_volatile() const noexcept;

	//! \brief Get a copy of this identifier as non-reference type.
	//! \return *this as non-reference type.
	KM_RTTI_API [[nodiscard]] cvr_type without_reference() const noexcept;

	//! \brief Check if an object of this type can be casted to the given target type.
	//! \note This function may be slow because it can perform base class and/or function lookups while checking for upcasting and conversions.
	//! \param t_target_type The target type.
	//! \return true if the cast is possible; false otherwise.
	KM_RTTI_API bool can_cast(cvr_type t_target_type) const;

	//! \brief Compute the hash for this identifier object.
	//! \param t_hash The hash object to use.
	template<typename Hash, std::enable_if_t<hashing::traits::is_hash_v<Hash>>* = nullptr>
	void hash(Hash& t_hash) const noexcept;

	bool operator==(cvr_type const& t_other) const noexcept { return (m_unqualified_type == t_other.m_unqualified_type) && (m_traits == t_other.m_traits); }
	bool operator!=(cvr_type const& t_other) const noexcept { return (m_unqualified_type != t_other.m_unqualified_type) || (m_traits != t_other.m_traits); }
	bool operator<(cvr_type const& t_other) const noexcept { return (m_unqualified_type < t_other.m_unqualified_type) || ((m_unqualified_type == t_other.m_unqualified_type) && (m_traits < t_other.m_traits)); }
	bool operator<=(cvr_type const& t_other) const noexcept { return (m_unqualified_type < t_other.m_unqualified_type) || ((m_unqualified_type == t_other.m_unqualified_type) && (m_traits <= t_other.m_traits)); }
	bool operator>(cvr_type const& t_other) const noexcept { return (m_unqualified_type > t_other.m_unqualified_type) || ((m_unqualified_type == t_other.m_unqualified_type) && (m_traits > t_other.m_traits)); }
	bool operator>=(cvr_type const& t_other) const noexcept { return (m_unqualified_type > t_other.m_unqualified_type) || ((m_unqualified_type == t_other.m_unqualified_type) && (m_traits >= t_other.m_traits)); }
	operator bool() const noexcept { return is_valid(); }

private:
	type m_unqualified_type;
	traits m_traits;
};

//! \brief Signal triggered when a type is removed.
//! \param t_type Identifier of the type being removed.
KM_RTTI_API extern KM_GLOBAL_SIGNAL(signal_type_removed, (type /*t_type*/));

template<typename Hash, std::enable_if_t<hashing::traits::is_hash_v<Hash>>*>
void type::hash(Hash& t_hash) const noexcept
{
	hashing::process(t_hash, hashing::object, m_info);
}

template<typename Hash, std::enable_if_t<hashing::traits::is_hash_v<Hash>>*>
void cvr_type::hash(Hash& t_hash) const noexcept
{
	hashing::process(t_hash, hashing::object, m_unqualified_type);
	hashing::process(t_hash, hashing::object, m_traits);
}

}

// The specialization of std::hash for km::rtti::type is based on FNV-1a.
template<>
struct std::hash<km::rtti::type> : km::hasher<km::rtti::type, km::hashing::fnv1a<std::size_t>> {};

// The specialization of std::hash for km::rtti::cvr_type is based on FNV-1a.
template<>
struct std::hash<km::rtti::cvr_type> : km::hasher<km::rtti::cvr_type, km::hashing::fnv1a<std::size_t>> {};
