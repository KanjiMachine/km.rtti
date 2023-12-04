//!
//! @file   km/rtti/type.h
//! @author KanjiMachine
//! @brief  Lightweight reference to a type info object and with a safer API.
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

//! @brief Flags that affect the lookup process for member functions within the find...() functions.
enum class lookup_option
{
	//! @brief No special behavior.
	none = 0,
	//! @brief Also search into base classes, recursively (only for class types).
	base_classes = bit(0),
	//! @brief Treat the arguments types list as actual argument types.
	//! Type cast check (with cvr_type::can_cast()) is performed when matching the function signature.
	//! If it's not set, then the types are considered as formal argument types, thus requiring an exact signature match.
	//! Always keep in mind that lookup by actual arguments is _a lot_ slower than lookup by formal arguments because of cast compatibility checks.
	actual_arguments = bit(1),
	//! @brief Allow use of default argument values when matching the signature.
	default_arguments = bit(2),
	//! @brief Ignore non-static functions that can't be invoked on a const 'this'.
	const_this = bit(3),
	//! @brief Ignore non-static functions that can't be invoked on a volatile 'this'.
	volatile_this = bit(4)
};
KM_DEFINE_BIT_MASK_TYPE(lookup_options, lookup_option)

//! @brief RTTI type identifier.
class type
{
	friend class object;

public:
	//! @brief Create a type identifier.
	//! @param t_info The type info object that the identifier refers to.
	KM_RTTI_API type(info::type_info* t_info = nullptr) noexcept;

	type(type const&) noexcept = default;
	KM_RTTI_API type(type&&) noexcept;
	~type() noexcept = default;

	//! @brief Get an invalid identifier.
	//! @return An invalid identifier.
	static type invalid() noexcept { return {}; }

	//! @brief Check whether this identifier is valid or not.
	//! @return true if it's valid; false otherwise.
	bool is_valid() const noexcept { return m_info != nullptr; }

	//! @brief Check whether this identifier represents a void type or not.
	//! @return true if it represents a void type; false otherwise (e.g. invalid identifier).
	KM_RTTI_API bool is_void() const noexcept;

	//! @brief Check whether this identifier represents an arithmethic type or not.
	//! @return true if it represents an arithmethic type; false otherwise (e.g. invalid identifier).
	KM_RTTI_API bool is_arithmetic() const noexcept;

	//! @brief Check whether this identifier represents a pointer type or not.
	//! @return true if it represents a pointer type; false otherwise (e.g. invalid identifier).
	KM_RTTI_API bool is_pointer() const noexcept;

	//! @brief Check whether this identifier represents a pointer-to-object type or not.
	//! @return true if it represents a pointer-to-object type; false otherwise (e.g. invalid identifier).
	KM_RTTI_API bool is_object_pointer() const noexcept;

	//! @brief Check whether this identifier represents a pointer-to-function type or not.
	//! @return true if it represents a pointer-to-function type; false otherwise (e.g. invalid identifier).
	KM_RTTI_API bool is_function_pointer() const noexcept;

	//! @brief Check whether this identifier represents an enumeration type or not.
	//! @return true if it represents an enumeration type; false otherwise (e.g. invalid identifier).
	KM_RTTI_API bool is_enum() const noexcept;

	//! @brief Check whether this identifier represents a class or struct type or not.
	//! @return true if it represents a class or struct type; false otherwise (e.g. invalid identifier).
	KM_RTTI_API bool is_class() const noexcept;

	//! @brief Check whether this identifier represents an union type or not.
	//! @return true if it represents an union type; false otherwise (e.g. invalid identifier).
	KM_RTTI_API bool is_union() const noexcept;

	//! @brief Check whether this identifier represents a function type or not.
	//! @return true if it represents a function type; false otherwise (e.g. invalid identifier).
	KM_RTTI_API bool is_function() const noexcept;

	//! @brief Check whether this identifier represents an array type or not.
	//! @return true if it represents an array type; false otherwise (e.g. invalid identifier).
	KM_RTTI_API bool is_array() const noexcept;

	//! @brief Check whether this identifier represents a bounded array type or not.
	//! Bounded array types always have size > 0.
	//! @return true if it represents a bounded array type; false otherwise (e.g. invalid identifier).
	KM_RTTI_API bool is_bounded_array() const noexcept;

	//! @brief Check whether this identifier represents an unbounded array type or not.
	//! Unbounded array types always have a size of 0.
	//! @return true if it represents an unbounded array type; false otherwise (e.g. invalid identifier).
	KM_RTTI_API bool is_unbounded_array() const noexcept;

	//! @brief Check whether this identifier represents a pointer-to-member type or not.
	//! @return true if it represents a pointer-to-member type; false otherwise (e.g. invalid identifier).
	KM_RTTI_API bool is_member_pointer() const noexcept;

	//! @brief Check whether this identifier represents a pointer-to-member-object type or not.
	//! @return true if it represents a pointer-to-member-object type; false otherwise (e.g. invalid identifier).
	KM_RTTI_API bool is_member_object_pointer() const noexcept;

	//! @brief Check whether this identifier represents a pointer-to-member-function type or not.
	//! @return true if it represents a pointer-to-member-function type; false otherwise (e.g. invalid identifier).
	KM_RTTI_API bool is_member_function_pointer() const noexcept;

	//! @brief Check whether this identifier represents an object type or not.
	//! Object types have non-zero size and alignment, and can be stored in RTTI objects.
	//! Contrary to C++, unbounded array types are not considered object types because their size is 0.
	//! @return true if it represents an object type; false otherwise (e.g. invalid identifier).
	KM_RTTI_API bool is_object() const noexcept;

	//! @brief Check whether this identifier represents an aligned type or not.
	//! Aligned types are object types whose size is multiple of its alignment; such types can be allocated contiguously in an array.
	//! @return true if it represents an aligned type; false otherwise (e.g. invalid identifier).
	KM_RTTI_API bool is_aligned() const noexcept;

	//! @brief Get the type's name.
	//! @return The type's name; an empty string if this is an invalid identifier.
	KM_RTTI_API const_string_view get_name() const noexcept;

	//! @brief Get the type's size.
	//! @return The type's size; 0 if this is an invalid identifier.
	KM_RTTI_API std::size_t get_size() const noexcept;

	//! @brief Get the type's alignment.
	//! Alignment values are guaranteed to be either 0 or a power of 2.
	//! @return The type's alignment; 0 if this is an invalid identifier.
	KM_RTTI_API std::size_t get_alignment() const noexcept;

	//! @brief Check whether this identifier's type is default constructible.
	//! @return true if it's default constructible; false otherwise.
	KM_RTTI_API bool is_default_constructible() const noexcept;

	//! @brief Check whether this identifier's type is copy constructible.
	//! @return true if it's copy constructible; false otherwise.
	KM_RTTI_API bool is_copy_constructible() const noexcept;

	//! @brief Check whether this identifier's type is move constructible.
	//! @return true if it's move constructible; false otherwise.
	KM_RTTI_API bool is_move_constructible() const noexcept;

	//! @brief Check whether this identifier's type is destructible.
	//! @return true if it's destructible; false otherwise.
	KM_RTTI_API bool is_destructible() const noexcept;

	//! @brief Check whether this identifier's type is copy assignable.
	//! @return true if it's copy assignable; false otherwise.
	KM_RTTI_API bool is_copy_assignable() const noexcept;

	//! @brief Check whether this identifier's type is move assignable.
	//! @return true if it's move assignable; false otherwise.
	KM_RTTI_API bool is_move_assignable() const noexcept;

	//! @brief Allocate memory for a single object of this type.
	//! This method only allocates memory; the object must be initialized later with create().
	//! The allocated memory must be freed with deallocate().
	//! This method is supported only for object types.
	//! @return A pointer to an allocated memory block suitable for creating an object of this type on success; nullptr otherwise.
	KM_RTTI_API void* allocate() const;

	//! @brief Allocate memory for a contiguous sequence of objects of this type.
	//! This method only allocates memory; the objects must be initialized later with create().
	//! The allocated memory must be freed with deallocate(t_count) by providing the same value of t_count.
	//! This method is supported only for object types; non-aligned types support only t_count == 1.
	//! @param t_count How many objects to allocate memory for. Using a value of 1 is equivalent to calling the overloaded version without arguments.
	//! @return A pointer to an allocated memory block suitable for creating t_count contiguous objects of this type on success; nullptr otherwise.
	KM_RTTI_API void* allocate(std::size_t t_count) const;

	//! @brief Deallocate a memory block previously allocated by allocate().
	//! This method is supported only for object types.
	//! @param t_memory_block A pointer obtained by a previous call to allocate() or allocate(1).
	//! @return true on success; false otherwise.
	KM_RTTI_API bool deallocate(void* t_memory_block) const noexcept;

	//! @brief Deallocate a memory block previously allocated by allocate().
	//! This method is supported only for object types; non-aligned types support only t_count == 1.
	//! @param t_memory_block A pointer obtained by a previous call to allocate(t_count) (or allocate() if t_count == 1).
	//! @param t_count How many objects the memory was allocated for. Using a value of 1 is equivalent to calling the overloaded version without arguments.
	//! @return true on success; false otherwise.
	KM_RTTI_API bool deallocate(void* t_memory_block, std::size_t t_count) const noexcept;

	//! @brief Construct an object of this type and perform default initialization.
	//! In order to support this function, the type must be default constructible and destructible.
	//! On success, the created object MUST be destroyed later with destroy().
	//! @param t_memory_block Pointer to a suitable block of memory where the object will be constructed.
	//! @return true on success; false otherwise (e.g. not supported).
	KM_RTTI_API bool create(void* t_memory_block, default_initialization_tag) const;

	//! @brief Construct an object of this type and perform value initialization.
	//! In order to support this function, the type must be default constructible and destructible.
	//! On success, the created object MUST be destroyed later with destroy().
	//! @param t_memory_block Pointer to a suitable block of memory where the object will be constructed.
	//! @return true on success; false otherwise (e.g. not supported).
	KM_RTTI_API bool create(void* t_memory_block, value_initialization_tag) const;

	//! @brief Construct an object of this type and perform copy initialization from another object.
	//! In order to support this function, the type must be copy constructible and destructible.
	//! On success, the created object MUST be destroyed later with destroy().
	//! @param t_memory_block Pointer to a suitable block of memory where the object will be constructed.
	//! @param t_other Object from which copy initialization will be performed.
	//! @return true on success; false otherwise (e.g. t_other is not convertible (via object::cast()) to t_type).
	KM_RTTI_API bool create(void* t_memory_block, copy_initialization_tag, object const& t_other) const;

	//! @brief Construct an object of this type and perform copy initialization from another object.
	//! In order to support this function, the type must be copy constructible and destructible.
	//! On success, the created object MUST be destroyed later with destroy().
	//! @param t_memory_block Pointer to a suitable block of memory where the object will be constructed.
	//! @param t_other Pointer to an object of this type from which copy initialization will be performed.
	//! @return true on success; false otherwise (e.g. t_other is nullptr).
	KM_RTTI_API bool create(void* t_memory_block, copy_initialization_tag, void const* t_other) const;

	//! @brief Construct an object of this type and perform move initialization from another object.
	//! In order to support this function, the type must be move constructible and destructible.
	//! On success, the created object MUST be destroyed later with destroy().
	//! @param t_memory_block Pointer to a suitable block of memory where the object will be constructed.
	//! @param t_other Object from which move initialization will be performed.
	//! @return true on success; false otherwise (e.g. t_other is not convertible (via object::cast()) to t_type).
	KM_RTTI_API bool create(void* t_memory_block, move_initialization_tag, object const& t_other) const;

	//! @brief Construct an object of this type and perform move initialization from another object.
	//! In order to support this function, the type must be move constructible and destructible.
	//! On success, the created object MUST be destroyed later with destroy().
	//! @param t_memory_block Pointer to a suitable block of memory where the object will be constructed.
	//! @param t_other Pointer to an object of this type from which move initialization will be performed.
	//! @return true on success; false otherwise (e.g. t_other is nullptr).
	KM_RTTI_API bool create(void* t_memory_block, move_initialization_tag, void* t_other) const noexcept;

	//! @brief Allocate an object of this type and initialize it using a custom constructor.
	//! The created object MUST be destroyed later with destroy().
	//! @return A pointer to the created object, or nullptr if this type is not an object type or not constructible with the given arguments or not destructible.
	//! In order to support this function, the type must be destructible and have a custom constructor function that accepts the given arguments.
	//! On success, the created object MUST be destroyed later with destroy().
	//! @param t_memory_block Pointer to a suitable block of memory where the object will be constructed.
	//! @param t_args Arguments to forward to the custom constructor.
	//! @return true on success; false otherwise (e.g. not supported).
	KM_RTTI_API bool create(void* t_memory_block, custom_initialization_tag, span<object const> t_args) const;

	//! @brief Destroy an object of this type previously created with create().
	//! This function doesn't free the object's memory.
	//! @param t_object A pointer to the object to destroy.
	//! @return true on success; false otherwise (e.g. not supported).
	KM_RTTI_API bool destroy(void* t_object) const noexcept;

	//! @brief Perform copy assignment of an object of this type from another object.
	//! In order to support this function, the type must be copy assignable.
	//! @param t_object Pointer to the object to assign to.
	//! @param t_other Object from which copy assignment will be performed.
	//! @return true on success; false otherwise (e.g. t_other is not convertible (via object::cast()) to t_type).
	KM_RTTI_API bool assign(void* t_object, copy_initialization_tag, object const& t_other) const;

	//! @brief Perform copy assignment of an object of this type from another object.
	//! In order to support this function, the type must be copy assignable.
	//! @param t_object Pointer to the object to assign to.
	//! @param t_other Pointer to the object to assign from.
	//! @return true on success; false otherwise (e.g. t_other is nullptr).
	KM_RTTI_API bool assign(void* t_object, copy_initialization_tag, void const* t_other) const;

	//! @brief Perform move assignment of an object of this type from another object.
	//! In order to support this function, the type must be move assignable.
	//! @param t_object Pointer to the object to assign to.
	//! @param t_other Object from which move assignment will be performed.
	//! @return true on success; false otherwise (e.g. t_other is not convertible (via object::cast()) to t_type).
	KM_RTTI_API bool assign(void* t_object, move_initialization_tag, object const& t_other) const;

	//! @brief Perform move assignment of an object of this type from another object.
	//! In order to support this function, the type must be move assignable.
	//! @param t_object Pointer to the object to assign to.
	//! @param t_other Pointer to the object to assign from.
	//! @return true on success; false otherwise (e.g. t_other is nullptr).
	KM_RTTI_API bool assign(void* t_object, move_initialization_tag, void* t_other) const noexcept;

	//! @brief Get the pointee type for this pointer type.
	//! @return The pointee type if this type is a pointer type; an invalid type otherwise.
	KM_RTTI_API cvr_type get_pointee_type() const noexcept;

	//! @brief Check whether this pointer type supports dereferencing.
	//! Some pointer types (e.g. void*, any pointer to function type) cannot be dereferenced.
	//! @return true if dereferencing is supported; false otherwise.
	KM_RTTI_API bool can_be_dereferenced() const noexcept;

	//! @brief Dereference an object of this pointer type.
	//! Any attempt to dereference a pointer to cv-qualified type using this method will fail.
	//! @param t_pointer Pointer to the object of this pointer type to dereference (a pointer to 'pointer to object').
	//! @return A pointer to the dereferenced object (a pointer to 'object') on success; nullptr otherwise.
	KM_RTTI_API void* dereference(void const* t_pointer) const;

	//! @brief Dereference an object of this pointer type.
	//! Any attempt to dereference a pointer to volatile using this method will fail.
	//! @param t_pointer Pointer to the object of this pointer type to dereference (a pointer to 'pointer to object').
	//! @return A const pointer to the dereferenced object (a pointer to 'object') on success; nullptr otherwise.
	KM_RTTI_API void const* dereference_const(void const* t_pointer) const;

	//! @brief Dereference an object of this pointer type.
	//! Any attempt to dereference a pointer to const using this method will fail.
	//! @param t_pointer Pointer to the object of this pointer type to dereference (a pointer to 'pointer to object').
	//! @return A volatile pointer to the dereferenced object (a pointer to 'object') on success; nullptr otherwise.
	KM_RTTI_API void volatile* dereference_volatile(void const* t_pointer) const;

	//! @brief Dereference an object of this pointer type.
	//! @param t_pointer Pointer to the object of this pointer type to dereference (a pointer to 'pointer to object').
	//! @return A const volatile pointer to the dereferenced object (a pointer to 'object') on success; nullptr otherwise.
	KM_RTTI_API void const volatile* dereference_const_volatile(void const* t_pointer) const;

	//! @brief Get the underlying type for this enum type.
	//! @return The underlying type if this type is an enum type; an invalid type otherwise.
	KM_RTTI_API type get_underlying_type() const noexcept;

	//! @brief Get the amount of enumerators for this enum type.
	//! @return The amount of enumerators if this type is an enum type; 0 otherwise.
	KM_RTTI_API std::size_t get_enumerators_count() const;

	//! @brief Get the value of the enumerator at t_index for this enum type.
	//! @return An object holding the enumerator's value on success; an empty object otherwise.
	KM_RTTI_API object get_enumerator_value(std::size_t t_index) const;

	//! @brief Get the name of the enumerator at t_index for this enum type.
	//! @return A string view holding the enumerator's name on success; an empty string view otherwise.
	KM_RTTI_API const_string_view get_enumerator_name(std::size_t t_index) const;

	//! @brief Check whether this type is a base class of a given type.
	//! @param t_type The class to check.
	//! @return true if this type is a base class of t_type; false otherwise.
	KM_RTTI_API bool is_base_of(type t_type) const noexcept;

	//! @brief Check whether this type is a class that derives from a given type.
	//! @param t_type The class to check.
	//! @return true if this type is a class that derives from t_type; false otherwise.
	KM_RTTI_API bool is_derived_of(type t_type) const noexcept;

	//! @brief Get the amount of base classes of this class type.
	//! @return The amount of base classes on success; 0 otherwise.
	KM_RTTI_API std::size_t get_base_classes_count() const noexcept;

	//! @brief Get the base class at index.
	//! @param t_index The index of the base class to get.
	//! @return The base class' type on success; an invalid type otherwise.
	KM_RTTI_API type get_base_class(std::size_t t_index) const noexcept;

	//! @brief Cast a pointer to an object of this class type to one of its base class types (upcasting).
	//! Upcasting of pointers to volatile values is not supported.
	//! @param t_type The base type to cast to.
	//! @param t_object Pointer to the object of this type to cast.
	//! @param t_direct_cast_only If true, then only cast to direct base classes is allowed.
	//! @return A pointer to the base class type object with the same qualifiers as t_object on success; nullptr otherwise.
	KM_RTTI_API void* upcast(type t_type, void* t_object, bool t_direct_cast_only = false) const;
	KM_RTTI_API void const* upcast(type t_type, void const* t_object, bool t_direct_cast_only = false) const;

	//! @brief Cast a pointer to an object of this class type to one of its derived class types (downcasting).
	//! Downcasting of pointers to volatile values is not supported.
	//! @param t_type The derived type to cast to.
	//! @param t_object Pointer to the object of this type to cast.
	//! @param t_direct_cast_only If true, then only cast to direct derived classes is allowed.
	//! @return A pointer to the derived class type object with the same qualifiers as t_object on success; nullptr otherwise.
	KM_RTTI_API void* downcast(type t_type, void* t_object, bool t_direct_cast_only = false) const;
	KM_RTTI_API void const* downcast(type t_type, void const* t_object, bool t_direct_cast_only = false) const;

	//! @brief Get the amount of member variables in this class type (base classes excluded).
	//! @return The amount of member variables in this class type on success; 0 otherwise.
	KM_RTTI_API std::size_t get_variables_count() const noexcept;

	//! @brief Get the member variable at t_index.
	//! Base classes are excluded.
	//! @param t_index The index of the variable.
	//! @return The member variable on success; an invalid variable otherwise.
	KM_RTTI_API variable get_variable(std::size_t t_index) const noexcept;

	//! @brief Find a member variable by name.
	//! @param t_member_variable_name The name of the member variable to look for.
	//! @param t_lookup_options Options that affect the lookup process; options except BaseClasses are ignored.
	//! @return The first member variable with the given name on success; an invalid variable otherwise.
	KM_RTTI_API variable find_variable(const_string_view t_member_variable_name, lookup_options t_lookup_options = lookup_option::none) const;

	//! @brief Find member variables by name.
	//! @param t_member_variable_name The name of the member variables to look for.
	//! @param t_lookup_options Options that affect the lookup process; options except BaseClasses are ignored.
	//! @return A vector containing all the member variables with the given name on success; an empty vector otherwise.
	KM_RTTI_API std::vector<variable> find_variables(const_string_view t_member_variable_name, lookup_options t_lookup_options = lookup_option::none) const;

	//! @brief Get the amount of member functions in this type (base classes excluded for class types).
	//! @return The amount of member functions in this type on success; 0 otherwise.
	KM_RTTI_API std::size_t get_functions_count() const noexcept;

	//! @brief Get the member function at t_index.
	//! Base classes are excluded for class types.
	//! @param t_index The index of the function.
	//! @return The member function on success; an invalid function otherwise.
	KM_RTTI_API function get_function(std::size_t t_index) const noexcept;

	//! @brief Get all the constructor functions for this type.
	//! Any static member function whose return type (including cvr-qualifiers) matches the object type is considered a constructor function.
	//! @return A vector containing all the constructor functions for this type.
	KM_RTTI_API std::vector<function> get_constructors() const;

	//! @brief Get all the converting constructor functions for this type.
	//! @return A vector containing all the converting constructor functions for this type.
	KM_RTTI_API std::vector<function> get_converting_constructors() const;

	//! @brief Get all the conversion operator functions for this type.
	//! @return A vector containing all the conversion operator functions for this type.
	KM_RTTI_API std::vector<function> get_conversion_operators() const;

	//! @brief Find a member function by name.
	//! @param t_member_function_name The name of the member function to look for.
	//! @param t_lookup_options Options that affect the lookup process; the options actual_arguments and default_arguments are ignored.
	//! @return The first member function with the given name on success; an invalid function otherwise.
	KM_RTTI_API function find_function(const_string_view t_member_function_name, lookup_options t_lookup_options = lookup_option::none) const;

	//! @brief Find a member function by name and argument types.
	//! @param t_member_function_name The name of the member function to look for.
	//! @param t_argument_types The argument types that the function must accept.
	//! @param t_lookup_options Options that affect the lookup process.
	//! @return The first member function with the given name and whose signature is compatible with the arguments type list on success; an invalid function otherwise.
	KM_RTTI_API function find_function(const_string_view t_member_function_name, span<cvr_type const> t_argument_types, lookup_options t_lookup_options = lookup_option::none) const;

	//! @brief Find member functions by name.
	//! This method returns a set of overloaded functions.
	//! @param t_member_function_name The name of the member functions to look for.
	//! @param t_lookup_options Options that affect the lookup process; the options actual_arguments and default_arguments are ignored.
	//! @return A vector containing all the member functions with the given name on success; an empty vector otherwise.
	KM_RTTI_API std::vector<function> find_functions(const_string_view t_member_function_name, lookup_options t_lookup_options = lookup_option::none) const;

	//! @brief Find member functions by name and argument types.
	//! This method returns a set of overloaded functions.
	//! @param t_member_function_name The name of the member functions to look for.
	//! @param t_argument_types The argument types that the function must accept.
	//! @param t_lookup_options Options that affect the lookup process.
	//! @return A vector containing all the member functions with the given name and whose signature is compatible with the arguments type list on success; an empty vector otherwise.
	KM_RTTI_API std::vector<function> find_functions(const_string_view t_member_function_name, span<cvr_type const> t_argument_types, lookup_options t_lookup_options = lookup_option::none) const;

	//! @brief Find a constructor function for this type that is compatible with the given argument types.
	//! @param t_argument_types The argument types that the constructor function must accept.
	//! @param t_lookup_options Options that affect the lookup process; options except actual_arguments and default_arguments are ignored.
	//! @return The first constructor function whose signature is compatible with the arguments type list on success; an invalid function otherwise.
	KM_RTTI_API function find_constructor(span<cvr_type const> t_argument_types, lookup_options t_lookup_options = lookup_option::none) const;

	//! @brief Find constructor functions for this type that are compatible with the given argument types.
	//! This method returns a set of overloaded functions.
	//! @param t_argument_types The argument types that the constructor function must accept.
	//! @param t_lookup_options Options that affect the lookup process; options except actual_arguments and default_arguments are ignored.
	//! @return A vector containing all the constructor functions whose signature is compatible with the arguments type list on success; an empty vector otherwise.
	KM_RTTI_API std::vector<function> find_constructors(span<cvr_type const> t_argument_types, lookup_options t_lookup_options = lookup_option::none) const;

	//! @brief Find a converting constructor function from a specific type to this type.
	//! The option const_this and volatile_this apply to the source type instead of this type.
	//! @param t_type The type to convert from.
	//! @param t_lookup_options Options that affect the lookup process; all the options are currently ignored.
	//! @return The first converting constructor function that converts from t_type on success; an invalid function otherwise.
	KM_RTTI_API function find_converting_constructor(cvr_type t_type, lookup_options t_lookup_options = lookup_option::none) const;

	//! @brief Find converting constructor functions from a specific type to this type.
	//! The option const_this and volatile_this apply to the source type instead of this type.
	//! This method returns a set of overloaded functions.
	//! @param t_type The type to convert from.
	//! @param t_lookup_options Options that affect the lookup process; all the options are currently ignored.
	//! @return A vector containing all the converting constructor functions that convert from t_type on success; an empty vector otherwise.
	KM_RTTI_API std::vector<function> find_converting_constructors(cvr_type t_type, lookup_options t_lookup_options = lookup_option::none) const;

	//! @brief Find a conversion operator function from this type to a specific type.
	//! @param t_type The type to convert to.
	//! @param t_lookup_options Options that affect the lookup process; options except const_this and volatile_this are ignored.
	//! @return The first conversion operator function that converts to t_type on success; an invalid function otherwise.
	KM_RTTI_API function find_conversion_operator(cvr_type t_type, lookup_options t_lookup_options = lookup_option::none) const;

	//! @brief Find conversion operator functions from this type to a specific type.
	//! This method returns a set of overloaded functions.
	//! @param t_type The type to convert to.
	//! @param t_lookup_options Options that affect the lookup process; options except const_this and volatile_this are ignored.
	//! @return A vector containing all the conversion operator functions that converts to t_type on success; an empty vector otherwise.
	KM_RTTI_API std::vector<function> find_conversion_operators(cvr_type t_type, lookup_options t_lookup_options = lookup_option::none) const;

	//! @brief Get the return type for this function type.
	//! @return The return type if this type is a function type; an invalid type otherwise.
	KM_RTTI_API cvr_type get_return_type() const noexcept;

	//! @brief Get the argument types for this function type.
	//! @return A span with the argument types if this type is a function type; an empty span otherwise.
	KM_RTTI_API span<cvr_type const> get_argument_types() const noexcept;

	//! @brief Get the element type for this array type.
	//! @return The element type if this type is an array type; an invalid type otherwise.
	KM_RTTI_API type get_element_type() const noexcept;

	//! @brief Get the extent (the number of elements) of this array type.
	//! Unbound array types have an extent of 0.
	//! @return The extent if this type is an array type; 0 otherwise.
	KM_RTTI_API std::size_t get_extent() const noexcept;

	//! @brief Get the rank (the number of dimensions) of this array type.
	//! @return The rank if this type is an array type; 0 otherwise.
	KM_RTTI_API std::size_t get_rank() const noexcept;

	//! @brief Check whether this array type supports accessing its elements.
	//! Some array types (e.g. unbounded arrays) don't support this operation.
	//! @return true if dereferencing is supported; false otherwise.
	KM_RTTI_API bool can_access_elements() const noexcept;

	//! @brief Access an element of this array type.
	//! @param t_array Pointer to the object of this array type to access.
	//! @param t_index Index of the element to access.
	//! @return A pointer to the object at index t_index in the array on success; nullptr otherwise (e.g. index out of range).
	KM_RTTI_API void* access_element(void* t_array, std::size_t t_index) const;
	KM_RTTI_API void const* access_element(void const* t_array, std::size_t t_index) const;
	KM_RTTI_API void volatile* access_element(void volatile* t_array, std::size_t t_index) const;
	KM_RTTI_API void const volatile* access_element(void const volatile* t_array, std::size_t t_index) const;

	//! @brief Get custom data attached to this type.
	//! @param t_uuid The UUID of the data object to retrieve.
	//! @return A const reference to the data on success; an empty object if no data with the given UUID was found.
	KM_RTTI_API object get_data(km::uuid t_uuid) const;

	//! @brief Increase the usage counter of the type info object.
	//! Type info objects with non-zero usage counter cannot be safely deleted, and an error will occur if it happens.
	//! @note This operation is thread-safe.
	KM_RTTI_API void up() const noexcept;

	//! @brief Decrease the usage counter of the type info object.
	//! Calling down() more times than up() is undefined behavior.
	//! @note This operation is thread-safe.
	KM_RTTI_API void down() const noexcept;

	//! @brief Compute the hash for this identifier object.
	//! @param t_hash The hash object to use.
	template<typename Hash, typename = std::enable_if_t<hashing::traits::is_hash_v<Hash>>>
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
	void _create_copy(void* t_memory_block, void const* t_other) const;
	void _create_move(void* t_memory_block, void* t_other) const noexcept;
	void _assign_copy(void* t_object, void const* t_other) const;
	void _assign_move(void* t_object, void* t_other) const noexcept;
	bool _upcast(void const*& t_result, type t_type, void const* t_object, bool t_direct_cast_only) const;
	bool _downcast(void const*& t_result, type t_type, void const* t_object, bool t_direct_cast_only) const;
	std::uintptr_t _access_element(std::uintptr_t t_first_element_address, std::size_t t_index) const;
	template<typename SearchResult>
	void _search_variables(SearchResult&& t_result, const_string_view t_member_variable_name, lookup_options t_lookup_options) const;
	template<typename SearchResult, typename FunctionLookupPolicy>
	void _search_functions(SearchResult&& t_result, FunctionLookupPolicy const& t_function_lookup_policy, lookup_options t_lookup_options) const;

protected:
	info::type_info* m_info;
};

//! @brief RTTI type identifier enriched with cvr-qualifiers (const, volatile, reference).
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
	KM_DEFINE_CLASS_BIT_MASK_TYPE(traits, trait)

public:
	//! @brief Create an invalid identifier.
	KM_RTTI_API cvr_type() noexcept;

	//! @brief Create an identifier.
	//! @param t_type Identifier of the unqualified type.
	//! @param t_is_const If true, then this identifier will be const-qualified.
	//! @param t_is_volatile If true, then this identifier will be volatile-qualified.
	//! @param t_is_reference If true and t_type is an object type, then this identifier will be a reference type (either lvalue-reference or rvalue-reference).
	//! @param t_is_rvalue_reference If true and t_is_reference is true and t_type is an object type, then this identifier will be an rvalue-reference type.
	KM_RTTI_API cvr_type(type t_type, bool t_is_const = false, bool t_is_volatile = false, bool t_is_reference = false, bool t_is_rvalue_reference = false) noexcept;

	//! @brief Create an invalid identifier.
	//! @return An invalid identifier.
	static cvr_type invalid() noexcept { return {}; }

	//! @brief Create an identifier representing a const non-volatile lvalue reference to a type.
	//! @param t_type The type.
	//! @return A const non-volatile lvalue reference type identifier on success; an invalid type otherwise.
	static cvr_type const_lvalue_reference(type t_type) noexcept { return { t_type, true, false, true }; }

	//! @brief Create an identifier representing a non-const non-volatile rvalue reference to a type.
	//! @param t_type The type.
	//! @return A non-const non-volatile rvalue reference type identifier on success; an invalid type otherwise.
	static cvr_type rvalue_reference(type t_type) noexcept { return { t_type, false, false, true, true }; }

	//! @brief Check whether this identifier is valid or not.
	//! @return true if it's valid; false otherwise.
	bool is_valid() const noexcept { return m_unqualified_type.is_valid(); }

	//! @brief Check the unqualified version of this type identifier.
	//! @return The unqualified type identifier.
	type get_unqualified_type() const noexcept { return m_unqualified_type; }

	//! @brief Check whether this identifier is const-qualified.
	//! @return true if it's const-qualified; false otherwise.
	bool is_const() const noexcept { return m_traits.has_any(trait::is_const); }

	//! @brief Check whether this identifier is volatile-qualified.
	//! @return true if it's volatile-qualified; false otherwise.
	bool is_volatile() const noexcept { return m_traits.has_any(trait::is_volatile); }

	//! @brief Check whether this identifier is a reference type.
	//! @return true if it's a reference type; false otherwise.
	bool is_reference() const noexcept { return m_traits.has_any(trait::is_reference); }

	//! @brief Check whether this identifier is a lvalue-reference type.
	//! @return true if it's a lvalue-reference type; false otherwise.
	bool is_lvalue_reference() const noexcept { return (m_traits & (trait::is_reference | trait::is_rvalue_reference)) == trait::is_reference; }

	//! @brief Check whether this identifier is a rvalue-reference type.
	//! @return true if it's a rvalue-reference type; false otherwise.
	bool is_rvalue_reference() const noexcept { return m_traits.has_all(trait::is_reference | trait::is_rvalue_reference); }

	//! @brief Get a copy of this identifier with the const qualifier added to it.
	//! @return *this with const qualifier.
	KM_RTTI_API [[nodiscard]] cvr_type with_const() const noexcept;

	//! @brief Get a copy of this identifier with the volatile qualifier added to it.
	//! @return *this with volatile qualifier.
	KM_RTTI_API [[nodiscard]] cvr_type with_volatile() const noexcept;

	//! @brief Get a copy of this identifier as lvalue-reference type.
	//! Reference types to non-object types are not allowed; the returned type will be the same as the original one.
	//! @return *this as lvalue-reference type if it's an object type; *this otherwise.
	KM_RTTI_API [[nodiscard]] cvr_type with_lvalue_reference() const noexcept;

	//! @brief Get a copy of this identifier as rvalue-reference type.
	//! Reference types to non-object types are not allowed; the returned type will be the same as the original one.
	//! @return *this as rvalue-reference type if it's an object type; *this otherwise.
	KM_RTTI_API [[nodiscard]] cvr_type with_rvalue_reference() const noexcept;

	//! @brief Get a copy of this identifier without the const qualifier added to it.
	//! @return *this without const qualifier.
	KM_RTTI_API [[nodiscard]] cvr_type without_const() const noexcept;

	//! @brief Get a copy of this identifier without the volatile qualifier added to it.
	//! @return *this without volatile qualifier.
	KM_RTTI_API [[nodiscard]] cvr_type without_volatile() const noexcept;

	//! @brief Get a copy of this identifier as non-reference type.
	//! @return *this as non-reference type.
	KM_RTTI_API [[nodiscard]] cvr_type without_reference() const noexcept;

	//! @brief Check if an object of this type can be casted to the given target type.
	//! This function may be slow because it can perform base class and/or function lookups while checking for upcasting and conversions.
	//! @param t_target_type The target type.
	//! @return true if the cast is possible; false otherwise.
	KM_RTTI_API bool can_cast(cvr_type t_target_type) const;

	//! @brief Compute the hash for this identifier object.
	//! @param t_hash The hash object to use.
	template<typename Hash, typename = std::enable_if_t<hashing::traits::is_hash_v<Hash>>>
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

//! @brief Signal triggered when a type is removed.
//! @param t_type Identifier of the type being removed.
KM_RTTI_API extern KM_GLOBAL_SIGNAL(signal_type_removed, (type /*t_type*/));

template<typename Hash, typename>
void type::hash(Hash& t_hash) const noexcept
{
	hashing::process(t_hash, hashing::object, m_info);
}

template<typename Hash, typename>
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
