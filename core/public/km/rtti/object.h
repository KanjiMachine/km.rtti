//!
//! @file   km/rtti/object.h
//! @author KanjiMachine
//! @brief  Type-erased object container (RTTI object).
//!

#pragma once

// C++
#include <optional>
#include <type_traits>
#include <utility>

// km.common
#include <km/bit_mask.h>
#include <km/class_utils.h>
#include <km/span.h>
#include <km/string_view.h>
#include <km/traits.h>

#include "tags.h"
#include "type.h"

namespace km::rtti
{

namespace traits
{

using namespace km::traits;

//! @brief Trait class that determines if a reference to an object of a specific type can be stored in an RTTI object (km::rtti::object).
//! Any object type can be stored as reference inside an RTTI object.
//! @tparam T The type to check; reference qualifiers are ignored.
template<typename T>
struct object_can_hold_reference : std::is_object<std::remove_reference_t<T>> {};

//! @brief Compile-time constant equal to true iff a reference to an object of a specific type can be stored in an RTTI object (km::rtti::object).
//! Any object type can be stored as reference inside an RTTI object.
//! @tparam T The type to check; reference qualifiers are ignored.
template<typename T>
constexpr bool object_can_hold_reference_v = object_can_hold_reference<T>::value;

//! @brief Trait class that determines if an object of a specific type can be stored in a km::rtti::object.
//! @tparam T The type to check; reference qualifiers are ignored.
template<typename T>
struct object_can_hold_value : std::conjunction <
	object_can_hold_reference<T>,
	// Volatile values can be stored in an RTTI object only by reference.
	std::negation<std::is_volatile<std::remove_reference_t<T>>>,
	// Unbounded array types are always incomplete types.
	std::negation<traits::is_unbounded_array<std::remove_reference_t<T>>>,
	// An RTTI object must be able to destroy its value.
	std::is_destructible<std::remove_reference_t<T>>
> {};

//! @brief Compile-time constant equal to true iff an object of a specific type can be stored in a km::rtti::object.
//! @tparam T The type to check; reference qualifiers are ignored.
template<typename T>
constexpr bool object_can_hold_value_v = object_can_hold_value<T>::value;

}

//! @brief Type-erased object container (RTTI object).
//! An RTTI object can store a single value of any object type or references to them, with the benefit of type erasure and other RTTI-enabled features.
//! The stored values have an identity (object semantics) and a state (value semantics); object and value semantics play different roles in the RTTI object API.
//! Constness of methods applies to object semantics: const methods CANNOT change the value's identity, but they MAY change the value's state if the value itself is not const.
//! RTTI objects increase the usage count of the value's type when they hold a valid value, and decrease it upon destruction; destroying an object's value type before destroying its value will result in an error.
//! Support for 'volatile' is limited to references.
//! RTTI objects are not copyable in the C++ sense, because the stored value might not be copyable; however, it's still possible to "copy" an RTTI object with copy().
class KM_RTTI_API object : no_copy
{
public:
	//! @brief Size of object's local storage.
	//! A bigger value allows to allocate bigger objects in place (if alignment requirements are met),
	//! which means less heap allocations at the cost of an increased size of object.
	//! Using a value of 0 disables local storage (all the objects will be allocated on the heap).
	//! @note Changing this value breaks binary compatibility, so be careful.
	static constexpr std::size_t local_storage_size{
#ifdef KM_OBJECT_LOCAL_STORAGE_SIZE
		KM_OBJECT_LOCAL_STORAGE_SIZE
#else
		sizeof(void*)
#endif
	};

	//! @brief Alignment requirements for object's local storage.
	//! This value must be a power of 2 and cannot be smaller than sizeof(void*).
	//! Usually this value matches local_storage_size, but it's possible to use a different value for
	//! different alignment requirements; increasing this value too much might increase the size of
	//! object, but at the same time it allows types with bigger alignment requirements to fit into
	//! local storage.
	//! This value is irrelevant if local_storage_size is 0.
	//! @note Changing this value breaks binary compatibility, so be careful.
	static constexpr std::size_t local_storage_alignment{ (local_storage_size == 0) ? 0 : (
#ifdef KM_OBJECT_LOCAL_BUFFER_ALIGNMENT
		KM_OBJECT_LOCAL_BUFFER_ALIGNMENT
#else
		std::max(local_storage_size, sizeof(void*))
#endif
	)};

	static_assert((local_storage_size == 0) || ((local_storage_alignment >= sizeof(void*)) && ((local_storage_alignment & (local_storage_alignment - 1)) == 0)), "local_storage_alignment must be a power of 2 and cannot be smaller than sizeof(void*).");

private:
	//! @brief Value traits.
	enum class value_trait : std::size_t
	{
		//! @brief No traits.
		none = 0,
		//! @brief The object's data is stored in the local storage.
		local = bit_sz(0),
		//! @brief The object is const.
		is_const = bit_sz(1),
		//! @brief The object is volatile.
		is_volatile = bit_sz(2),
		//! @brief The object is a reference.
		is_reference = bit_sz(3),
		//! @brief The object hasn't been initialized yet.
		uninitialized = bit_sz(4)
	};
	KM_DEFINE_CLASS_BIT_MASK_TYPE(value_traits, value_trait)

	template<std::size_t Size, std::size_t Alignment>
	union storage
	{
		// 'mutable' is required in order to access and modify local storage from const methods,
		// as const-ness for object only applies to the value's identity, not the value itself.
		mutable unsigned char local_data[Size] alignas(Alignment);
		void* pointer_data;
	};

	template<std::size_t Alignment>
	union storage<0, Alignment>
	{
		//! Unused, but still required in order for code to compile, because discarded if-constexpr
		//! blocks in non-type-dependent contexts (non-templates) must compile regardless.
		char local_data;
		void* pointer_data;
	};

public:
	//! @brief Create an empty object.
	object();

	object(object&&);
	~object();

	//! @brief Determine whether object can use local storage for values.
	//! This is a compile-time setting.
	//! @return true if local storage is supported, false otherwse.
	static constexpr bool has_local_storage();

	//! @brief Construct an object of the given type with default-initialization.
	//! @tparam T The type of the value to create.
	//! @return An object holding a value of type T on success; an empty object otherwise.
	template<typename T, typename = std::enable_if_t<std::conjunction_v<traits::object_can_hold_value<T>, std::is_default_constructible<T>>>>
	static object make(default_initialization_tag);

	//! @brief Construct an object of the given type with value-initialization.
	//! @tparam T The type of the value to create.
	//! @return An object holding a value of type T on success; an empty object otherwise.
	template<typename T, typename = std::enable_if_t<std::conjunction_v<traits::object_can_hold_value<T>, std::is_default_constructible<T>>>>
	static object make(value_initialization_tag);

	//! @brief Construct an object of the given type with copy-initialization from another object of the same type.
	//! Copy construction from volatile values is not supported.
	//! @tparam T The type of the value to create (usually deduced automatically).
	//! @param t_other The object from which the value will be copy-constructed.
	//! @return An object holding a value of type T on success; an empty object otherwise.
	template<typename T, typename = std::enable_if_t<std::conjunction_v<traits::object_can_hold_value<T>, std::is_copy_constructible<T>, std::negation<std::is_volatile<T>>>>>
	static object make(copy_initialization_tag, T const& t_other);

	//! @brief Construct an object of the given type with move-initialization from another object of the same type.
	//! Move construction from volatile values is not supported.
	//! @tparam T The type of the value to create (usually deduced automatically).
	//! @param t_other The object from which the value will be move-constructed.
	//! @return An object holding a value of type T on success; an empty object otherwise.
	template<typename T, typename = std::enable_if_t<std::conjunction_v<traits::object_can_hold_value<std::remove_reference_t<T>>, std::is_rvalue_reference<T&&>, std::is_move_constructible<std::remove_reference_t<T>>, std::negation<std::is_volatile<std::remove_reference_t<T>>>>>>
	static object make(move_initialization_tag, T&& t_other);

	//! @brief Create a reference to a given object.
	//! If the object is cv-qualified, then the reference will inherit those qualifiers.
	//! @tparam T The type of the reference to create (usually deduced automatically).
	//! @param t_object The object to reference.
	//! @return An object holding a (potentially cv-qualified) reference to a value of type T on success; an empty object otherwise.
	template<typename T, typename = std::enable_if_t<traits::object_can_hold_reference_v<T>>>
	static object make(reference_initialization_tag, T& t_object);

	//! @brief Create a const reference to a given object.
	//! If the object is volatile, then the reference will be also volatile.
	//! @tparam T The type of the reference to create (usually deduced automatically).
	//! @param t_object The object to reference.
	//! @return An object holding a const (potentially volatile) reference to a value of type T on success; an empty object otherwise.
	template<typename T, typename = std::enable_if_t<traits::object_can_hold_reference_v<T>>>
	static object make(const_reference_initialization_tag, T const& t_object);

	//! @brief Create a volatile reference to a given object.
	//! If the object is const, then the reference will be also const.
	//! @tparam T The type of the reference to create (usually deduced automatically).
	//! @param t_object The object to reference.
	//! @return An object holding a (potentially const) volatile reference to a value of type T on success; an empty object otherwise.
	template<typename T, typename = std::enable_if_t<traits::object_can_hold_reference_v<T>>>
	static object make(volatile_reference_initialization_tag, T volatile& t_object);

	//! @brief Create a const volatile reference to a given object.
	//! @tparam T The type of the reference to create (usually deduced automatically).
	//! @param t_object The object to reference.
	//! @return An object holding a const volatile reference to a value of type T on success; an empty object otherwise.
	template<typename T, typename = std::enable_if_t<traits::object_can_hold_reference_v<T>>>
	static object make(const_volatile_reference_initialization_tag, T const volatile& t_object);

	//! @brief Check if this object is empty (it doesn't contain a value) or not.
	//! @return true if it's empty; false otherwise.
	bool is_empty() const;

	//! @brief Get the type of this object's value.
	//! @return This object's value type if it's not empty; an invalid type otherwise.
	type get_type() const;

	//! @brief Get the cvr-qualified type of this object's value.
	//! @return This object's value type with cvr-qualifiers if it's not empty; an invalid type otherwise.
	cvr_type get_cvr_type() const;

	//! @brief Check if this object's value is const or not.
	//! @return true if it's const; false otherwise.
	bool is_const() const;

	//! @brief Check if this object's value is volatile or not.
	//! @return true if it's volatile; false otherwise.
	bool is_volatile() const;

	//! @brief Check if this object's value is a reference to another value or not.
	//! @return true if it's a reference; false otherwise.
	bool is_reference() const;

	//! @brief Construct an object of the given type with default-initialization.
	//! @return true if the object was successfully created, false otherwise.
	bool create(default_initialization_tag, type t_type);

	//! @brief Construct an object of the given type with value-initialization.
	//! @return true if the object was successfully created, false otherwise.
	bool create(value_initialization_tag, type t_type);

	//! @brief Construct an object of the given type with copy-initialization from another object.
	//! @param t_type The type of the object to create.
	//! @param t_other Object from which copy initialization will be performed.
	//! @return true if the object was successfully created, false otherwise (e.g. t_other is not convertible (via cast()) to t_type).
	bool create(copy_initialization_tag, type t_type, object const& t_other);

	//! @brief Construct an object of the given type with copy-initialization from another object.
	//! @param t_type The type of the object to create.
	//! @param t_other Pointer to an object of type t_type from which copy initialization will be performed.
	//! @return true if the object was successfully created, false otherwise (e.g. t_other is nullptr).
	bool create(copy_initialization_tag, type t_type, void const* t_other);

	//! @brief Construct an object of the given type with move-initialization from another object.
	//! @param t_type The type of the object to create.
	//! @param t_other Object from which move initialization will be performed.
	//! @return true if the object was successfully created, false otherwise (e.g. t_other is not convertible (via cast()) to t_type).
	bool create(move_initialization_tag, type t_type, object const& t_other);

	//! @brief Construct an object of the given type with move-initialization from another object.
	//! @param t_type The type of the object to create.
	//! @param t_other Pointer to an object of type t_type from which move initialization will be performed.
	//! @return true if the object was successfully created, false otherwise (e.g. t_other is nullptr).
	bool create(move_initialization_tag, type t_type, void* t_other);

	//! @brief Construct an object of the given type by invoking a custom constructor function.
	//! @return true if the object was successfully created, false otherwise.
	bool create(custom_initialization_tag, type t_type, span<object const> t_args);

	//! @brief Construct a non-const non-volatile reference to an object of the given type.
	//! @param t_type The reference's type.
	//! @param t_object Pointer to the object of type t_type to reference.
	//! @return true if the object was successfully created, false otherwise.
	bool create(reference_initialization_tag, type t_type, void* t_object);

	//! @brief Construct a reference to an object of the given type.
	//! If the type has cv-qualifiers, then those qualifiers will be applied as well.
	//! @param t_type The reference's type; reference qualifiers are ignored.
	//! @param t_object Pointer to the object of type t_type to reference.
	//! @return true if the object was successfully created, false otherwise.
	bool create(reference_initialization_tag, cvr_type t_type, void* t_object);

	//! @brief Construct a const non-volatile reference to an object of the given type.
	//! @param t_type The reference's type.
	//! @param t_object Pointer to the object of type t_type to reference.
	//! @return true if the object was successfully created, false otherwise.
	bool create(const_reference_initialization_tag, type t_type, void const* t_object);

	//! @brief Construct a const reference to an object of the given type.
	//! If the type is volatile-qualified, then the qualifier will be applied as well.
	//! @param t_type The reference's type; const and reference qualifiers are ignored.
	//! @param t_object Pointer to the object of type t_type to reference.
	//! @return true if the object was successfully created, false otherwise.
	bool create(const_reference_initialization_tag, cvr_type t_type, void const* t_object);

	//! @brief Construct a non-const volatile reference to an object of the given type.
	//! @param t_type The reference's type.
	//! @param t_object Pointer to the object of type t_type to reference.
	//! @return true if the object was successfully created, false otherwise.
	bool create(volatile_reference_initialization_tag, type t_type, void volatile* t_object);

	//! @brief Construct a volatile reference to an object of the given type.
	//! If the type is const-qualified, then the qualifier will be applied as well.
	//! @param t_type The reference's type; volatile and reference qualifiers are ignored.
	//! @param t_object Pointer to the object of type t_type to reference.
	//! @return true if the object was successfully created, false otherwise.
	bool create(volatile_reference_initialization_tag, cvr_type t_type, void volatile* t_object);

	//! @brief Construct a const volatile reference to an object of the given type.
	//! @param t_type The reference's type.
	//! @param t_object Pointer to the object of type t_type to reference.
	//! @return true if the object was successfully created, false otherwise.
	bool create(const_volatile_reference_initialization_tag, type t_type, void const volatile* t_object);

	//! @brief Construct a const volatile reference to an object of the given type.
	//! @param t_type The reference's type; cvr-qualifiers are ignored.
	//! @param t_object Pointer to the object of type t_type to reference.
	//! @return true if the object was successfully created, false otherwise.
	bool create(const_volatile_reference_initialization_tag, cvr_type t_type, void const volatile* t_object);

	//! @brief Allocate storage for a value of the given type, but don't initialize it.
	//! If the call succeeds, then it's the responsibility of the caller to construct a value of the correct type
	//! on the storage (accessible via cast(get_type())) and call set_initialized() on this object afterwards.
	//! It's possible that this function doesn't perform any actual memory allocation upon success (e.g. if it uses local storage).
	//! @param t_type The type of the object for which storage will be allocated.
	//! @return true on success; false otherwise.
	bool create(no_initialization_tag, type t_type);

	//! @brief Construct an object of type T with default-initialization.
	//! @return true if the object was successfully created, false otherwise.
	template<typename T, typename = std::enable_if_t<std::conjunction_v<traits::object_can_hold_value<T>, std::is_default_constructible<T>>>>
	bool create(default_initialization_tag);

	//! @brief Construct an object of type T with value-initialization.
	//! @return true if the object was successfully created, false otherwise.
	template<typename T, typename = std::enable_if_t<std::conjunction_v<traits::object_can_hold_value<T>, std::is_default_constructible<T>>>>
	bool create(value_initialization_tag);

	//! @brief Construct an object of type T with copy-initialization from another object of the same type.
	//! copy construction from volatile values is not supported.
	//! @return true if the object was successfully created, false otherwise.
	template<typename T, typename = std::enable_if_t<std::conjunction_v<traits::object_can_hold_value<T>, std::is_copy_constructible<T>, std::negation<std::is_volatile<T>>>>>
	bool create(copy_initialization_tag, T const& t_other);

	//! @brief Construct an object of type T with move-initialization from another object of the same type.
	//! move construction from volatile values is not supported.
	//! @return true if the object was successfully created, false otherwise.
	template<typename T, typename = std::enable_if_t<std::conjunction_v<traits::object_can_hold_value<std::remove_reference_t<T>>, std::is_rvalue_reference<T&&>, std::is_move_constructible<std::remove_reference_t<T>>, std::negation<std::is_volatile<std::remove_reference_t<T>>>>>>
	bool create(move_initialization_tag, T&& t_other);

	//! @brief Construct a reference to an object of type T.
	//! If T is cv-qualified, then the reference will inherit those qualifiers.
	//! @return true if the object was successfully created, false otherwise.
	template<typename T, typename = std::enable_if_t<traits::object_can_hold_reference_v<T>>>
	bool create(reference_initialization_tag, T& t_object);

	//! @brief Construct a const reference to an object of type T.
	//! If T is volatile, then the reference will be also volatile.
	//! @return true if the object was successfully created, false otherwise.
	template<typename T, typename = std::enable_if_t<traits::object_can_hold_reference_v<T>>>
	bool create(const_reference_initialization_tag, T const& t_object);

	//! @brief Construct a volatile reference to an object of type T.
	//! If T is const, then the reference will be also const.
	//! @return true if the object was successfully created, false otherwise.
	template<typename T, typename = std::enable_if_t<traits::object_can_hold_reference_v<T>>>
	bool create(volatile_reference_initialization_tag, T volatile& t_object);

	//! @brief Construct a const volatile reference to an object of type T.
	//! @return true if the object was successfully created, false otherwise.
	template<typename T, typename = std::enable_if_t<traits::object_can_hold_reference_v<T>>>
	bool create(const_volatile_reference_initialization_tag, T const volatile& t_object);

	//! @brief Destroy this object's value.
	//! @return true if the object's value was successfully destroyed; false otherwise.
	bool destroy();

	//! @brief Perform copy assignment onto this object's value from another object.
	//! This operation is supported only if this object is non-const and non-volatile, its type is copy-assignable, and the target object is non-volatile.
	//! @param t_other Object from which copy assignment will be performed.
	//! @return true on success; false otherwise (e.g. t_other is not convertible (via cast()) to this object's type).
	bool assign(copy_initialization_tag, object const& t_other) const;

	//! @brief Perform copy assignment onto this object's value from another object.
	//! This operation is supported only if this object is non-const and non-volatile, its type is copy-assignable, and the target object is non-volatile.
	//! @param t_other Pointer to an object of the same type as this object from which copy assignment will be performed.
	//! @return true on success; false otherwise (e.g. t_other is nullptr).
	bool assign(copy_initialization_tag, void const* t_other) const;

	//! @brief Perform move assignment onto this object's value from another object.
	//! This operation is supported only if this object is non-const and non-volatile, its type is move-assignable, and the target object is non-const and non-volatile.
	//! @param t_other Object from which move assignment will be performed.
	//! @return true on success; false otherwise (e.g. t_other is not convertible (via cast()) to this object's type).
	bool assign(move_initialization_tag, object const& t_other) const;

	//! @brief Perform move assignment onto this object's value from another object.
	//! This operation is supported only if this object is non-const and non-volatile, its type is move-assignable, and the target object is non-const and non-volatile.
	//! @param t_other Pointer to an object of the same type as this object from which move assignment will be performed.
	//! @return true on success; false otherwise (e.g. t_other is nullptr).
	bool assign(move_initialization_tag, void* t_other) const;

	//! @brief Create an object obtained by copy construction from this object's value.
	//! Copy construction from volatile values is not supported.
	//! @return An object containing a copy of this value on success; an empty object otherwise.
	object copy() const;

	//! @brief Create an object obtained by move construction from this object's value.
	//! Move construction from const values will fail, yielding an empty object.
	//! Move construction from volatile values is not supported.
	//! @return An object containing this value's moved state on success; an empty object otherwise.
	object move() const;

	//! @brief Create an object holding a reference to this object's value.
	//! If this value is cv-qualified, the the reference will inherit those qualifiers.
	//! @return A (potentially cv-qualified) reference to this object on success; an empty object otherwise.
	object reference() const;
	
	//! @brief Create an object holding a const reference to this object's value.
	//! If this value is volatile, the the reference will be also volatile.
	//! @return A const (potentially volatile) reference to this object on success; an empty object otherwise.
	object const_reference() const;

	//! @brief Create an object holding a volatile reference to this object's value.
	//! If this value is const, the the reference will be also const.
	//! @return A (potentially const) volatile reference to this object on success; an empty object otherwise.
	object volatile_reference() const;

	//! @brief Create an object holding a const volatile reference to this object's value.
	//! @return A const volatile reference to this object on success; an empty object otherwise.
	object const_volatile_reference() const;

	//! @brief Upcast this object's value to the provided target type.
	//! If the target type's cv-qualifiers are incompatible with this object's qualifiers, then the cast will fail.
	//! Upcasting to a different type than this object's type is supported only for class types.
	//! Upcasting of objects with volatile-qualified type is not supported.
	//! @param t_type The type to upcast this object's value to; reference qualifiers are ignored.
	//! @return A (potentially const) reference object to this object's value upcasted to t_type on success; an empty object otherwise.
	object upcast(cvr_type t_type) const;

	//! @brief Upcast this object's value to the provided target type.
	//! If the target type's cv-qualifiers are incompatible with this object's qualifiers, then the cast will fail.
	//! Upcasting to a different type than this object's type is supported only for class types.
	//! Upcasting of objects with volatile-qualified type is not supported.
	//! @tparam T The type to upcast this object's value to; reference qualifiers are ignored.
	//! @return A (potentially const) reference object to this object's value upcasted to t_type on success; an empty object otherwise.
	template<typename T, typename = std::enable_if_t<traits::object_can_hold_reference_v<T>>>
	object upcast() const;

	//! @brief Convert this object's value to a different type.
	//! Converting constructors and conversion operators will be used to perform the conversion,
	//! with the former taking precedence over the latter in case of multiple conversion paths.
	//! Conversion to the same type as the object itself yields an empty object.
	//! @param t_type The type to convert this object to; cv-qualifiers are applied to the result, if possible (e.g. volatile can't be applied to non-references).
	//! @return A (potentially cvr-qualified) object of type t_type if there is a conversion path from the object's type to t_type and the conversion was successful; an empty object otherwise.
	object convert(cvr_type t_type) const;

	//! @brief Convert this object's value to another type.
	//! Converting constructors and conversion operators will be used to perform the conversion,
	//! with the former taking precedence over the latter in case of multiple conversion paths.
	//! Conversion to the same type as the object itself yields an empty object.
	//! @tparam T The type to convert this object to; cv-qualifiers are applied to the result, if possible (e.g. volatile can't be applied to non-references).
	//! @return A (potentially cvr-qualified) object of type t_type if there is a conversion path from the object's type to t_type and the conversion was successful; an empty object otherwise.
	template<typename T, typename = std::enable_if_t<traits::object_can_hold_value_v<T>>>
	object convert() const;

	//! @brief Cast this object's value to the provided target type.
	//! The cast operation is similar to C++ implicit cast, where upcasting or conversion is used, depending on the target type.
	//! @param t_type The type to cast this object to.
	//! @return An object of type t_type (including cvr-qualifiers) containing the result of the cast operation on success; an empty object otherwise.
	object cast(cvr_type t_type) const;

	//! @brief Cast this object's value to the provided target type.
	//! The cast operation is similar to C++ implicit cast, where upcasting or conversion is used, depending on the target type.
	//! @tparam T The type to cast this object to.
	//! @return An object of type T (including cvr-qualifiers) containing the result of the cast operation on success; an empty object otherwise.
	template<typename T, typename = std::enable_if_t<std::conditional_t<std::is_reference_v<T>, traits::object_can_hold_reference<T>, traits::object_can_hold_value<T>>::value>>
	object cast() const;

	//! @brief Check if this object's value can be casted (via cast()) to the provided target type.
	//! @param t_type The type to cast this object to.
	//! @return true if the object can be casted to t_type; false otherwise.
	bool can_cast(cvr_type t_type) const;

	//! @brief Check if this object's value can be casted (via cast()) to the provided target type.
	//! @param t_type The type to cast this object to.
	//! @return true if the object can be casted to t_type; false otherwise.
	template<typename T, typename = std::enable_if_t<std::conditional_t<std::is_reference_v<T>, traits::object_can_hold_reference<T>, traits::object_can_hold_value<T>>::value>>
	bool can_cast() const;

	//! @brief Dereference this pointer object.
	//! Some pointer types might not support dereferencing.
	//! @return A (potentially cv-qualified) reference to the pointee on success; an empty object otherwise.
	object dereference() const;

	//! @brief Access a member variable of this object's value.
	//! If the member variable is non-static, then the cv-qualifiers of this object will be added to the reference.
	//! @param t_member_variable_name The member variable's name.
	//! @return An object containing a (potentially const) reference to the member variable on success; an empty object otherwise.
	object access(const_string_view t_member_variable_name) const;

	//! @brief Invoke a member function on this object's value.
	//! @param t_member_function_name The member function's name.
	//! @param t_arguments The function arguments.
	//! @return An optional containing the return value of the function as object (an empty object if the function's return type is void) on success; an empty optional otherwise.
	std::optional<object> invoke(const_string_view t_member_function_name, span<object const> t_arguments) const;

	//! @brief Invoke a member function on this object's value.
	//! @param t_member_function_name The member function's name.
	//! @param t_arguments The function arguments.
	//! @param t_return_value Object that will receive the function's return value on success if the function's return type is non-void; it doesn't have to be empty.
	//! @return true if the function is invoked successfully; false otherwise (t_return_value is left in unspecified but valid state).
	bool invoke(const_string_view t_member_function_name, span<object const> t_arguments, object& t_return_value) const;

	//! @brief Set this object's value as const.
	void set_const();

	//! @brief Set this object's value as volatile.
	//! Only reference objects can be marked as volatile.
	void set_volatile();

	//! @brief Set this object's value storage as initialized.
	//! This method must be called after create(no_initialization_tag, ...) to complete the construction of the object's value.
	void set_initialized();

	//! @brief Get a raw pointer to the value stored inside this object.
	//! This method will fail if the object is cv-qualified.
	//! @return A pointer to the value stored inside this object on success; nullptr otherwise.
	void* get_raw_pointer() const;

	//! @brief Get a raw pointer to the value stored inside this object.
	//! This method will fail if the object is volatile-qualified.
	//! @return A pointer to the value stored inside this object on success; nullptr otherwise.
	void const* get_raw_const_pointer() const;

	//! @brief Get a raw pointer to the value stored inside this object.
	//! This method will fail if the object is const-qualified.
	//! @return A pointer to the value stored inside this object on success; nullptr otherwise.
	void volatile* get_raw_volatile_pointer() const;

	//! @brief Get a raw pointer to the value stored inside this object.
	//! @return A pointer to the value stored inside this object on success; nullptr otherwise.
	void const volatile* get_raw_const_volatile_pointer() const;

	object& operator=(object&&);

private:
	bool is_local() const;
	bool is_uninitialized() const;
	void* _get_data() const;
	bool _allocate(type t_type);
	void _deallocate();
	template<typename InitializationTag, typename ...Args>
	bool _create_value(InitializationTag, type t_type, Args&&... t_args);
	bool _create_reference(type t_type, value_traits t_reference_traits, void* t_object);
	void _move_from(object&& t_object);

private:
	storage<local_storage_size, local_storage_alignment> m_storage;
	type m_type;
	value_traits m_traits;
};

}

#include "object.inl"
