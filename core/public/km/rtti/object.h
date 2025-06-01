//!
//! \file   km/rtti/object.h
//! \author KanjiMachine
//! \brief  Type-erased object container (RTTI object).
//!

#pragma once

#include "tags.h"
#include "type.h"

// km.common
#include <km/bit_mask.h>
#include <km/macro_utils.h>
#include <km/span.h>
#include <km/string_view.h>
#include <km/traits.h>

// C++
#include <optional>
#include <type_traits>
#include <utility>

namespace km::rtti
{

inline namespace traits
{

//! \brief Trait class that determines if a reference to an object of a specific type can be stored
//! in a RTTI object (km::rtti::object).
//! \details Any object type can be stored as reference inside an RTTI object.
//! \tparam T The type to check; reference qualifiers are ignored.
template<typename T>
struct object_can_hold_reference : std::is_object<std::remove_reference_t<T>> {};

//! \brief Compile-time constant equal to true iff a reference to an object of a specific type can
//! be stored in a RTTI object (km::rtti::object).
//! \details Any object type can be stored as reference inside an RTTI object.
//! \tparam T The type to check; reference qualifiers are ignored.
template<typename T>
constexpr bool object_can_hold_reference_v = object_can_hold_reference<T>::value;

//! \brief Trait class that determines if an object of a specific type can be stored in a RTTI
//! object (km::rtti::object).
//! \tparam T The type to check; reference qualifiers are ignored.
template<typename T>
struct object_can_hold_value : std::conjunction<
	object_can_hold_reference<T>,
	// Volatile values can be stored in an RTTI object only by reference.
	std::negation<std::is_volatile<std::remove_reference_t<T>>>,
	// Unbounded array types are always incomplete types.
	std::negation<is_unbounded_array<std::remove_reference_t<T>>>,
	// An RTTI object must be able to destroy its value.
	std::is_destructible<std::remove_reference_t<T>>
> {};

//! \brief Compile-time constant equal to true iff an object of a specific type can be stored in a
//! RTTI object (km::rtti::object).
//! \tparam T The type to check; reference qualifiers are ignored.
template<typename T>
constexpr bool object_can_hold_value_v = object_can_hold_value<T>::value;

}

//! \brief Type-erased object container (RTTI object).
//! \details An RTTI object can hold a single value of any destructible object type, or a reference
//! to a value of any object type; it provides a convenient API to access RTTI features that operate
//! on objects. The RTTI object's content has an identity ('object semantics', which include the
//! content's type and qualifiers) and a state ('value semantics'). RTTI object's non-const methods
//! MAY modify the content's identity and state. RTTI object's const methods CANNOT modify the
//! content's identity, and MAY change the content's state ONLY if it's NOT const-qualified. An RTTI
//! object can hold volatile-qualified references, but it cannot hold volatile-qualified values. An
//! RTTI object is not copyable in the C++ sense, because its content might not be copyable;
//! however, it's still possible to "copy" an RTTI object with 'copy()'.
class object
{
	KM_NO_COPY(object)

public:
	//! \brief Size of object's local storage.
	//! \details A bigger value allows to allocate bigger objects in place (if alignment requirements
	//! are met), which means less heap allocations at the cost of an increased size of object. Using
	//! a value of 0 disables local storage (all the objects will be allocated on the heap).
	//! \warning Changing this value breaks binary compatibility, so be careful.
	static constexpr std::size_t local_storage_size{
#ifdef KM_OBJECT_LOCAL_STORAGE_SIZE
		KM_OBJECT_LOCAL_STORAGE_SIZE
#else
		sizeof(void*)
#endif
	};

	//! \brief Alignment requirements for object's local storage.
	//! \details This value must be a power of 2 and cannot be smaller than sizeof(void*).
	//! Usually this value matches local_storage_size, but it's possible to use a different value for
	//! different alignment requirements; increasing this value too much might increase the size of
	//! object, but at the same time it allows types with bigger alignment requirements to fit into
	//! local storage.
	//! \note This value is irrelevant if local_storage_size is 0.
	//! \warning Changing this value breaks binary compatibility, so be careful.
	static constexpr std::size_t local_storage_alignment{ (local_storage_size == 0) ? 0 : (
#ifdef KM_OBJECT_LOCAL_BUFFER_ALIGNMENT
		KM_OBJECT_LOCAL_BUFFER_ALIGNMENT
#else
		std::max(local_storage_size, alignof(void*))
#endif
	)};

	static_assert(
		(local_storage_size == 0) || (
			(local_storage_alignment >= alignof(void*)) &&
			is_power_of_2(local_storage_alignment)
		),
		"'local_storage_alignment' must be a power of 2 and cannot be smaller than alignof(void*)."
	);

private:
	//! \brief Object content traits.
	enum class value_trait : std::size_t
	{
		//! \brief No traits.
		none = 0,
		//! \brief The object's value is held in the local storage.
		local = bit_sz(0),
		//! \brief The object's content is const.
		is_const = bit_sz(1),
		//! \brief The object's content is volatile.
		is_volatile = bit_sz(2),
		//! \brief The object's content is a reference.
		is_reference = bit_sz(3),
		//! \brief The object's value hasn't been initialized yet.
		uninitialized = bit_sz(4)
	};
	KM_DEFINE_CLASS_BIT_MASK_TYPE(value_traits, (value_trait))

	template<std::size_t Size, std::size_t Alignment>
	union storage
	{
		// 'mutable' is required in order to access and modify local storage from const methods,
		// as const-ness for object only applies to the content's identity, not the content itself.
		mutable unsigned char local_data[Size] alignas(Alignment);
		void* pointer_data;
	};

	template<std::size_t Alignment>
	union storage<0, Alignment>
	{
		// Unused, but still required in order for code to compile, because discarded if-constexpr
		// blocks in non-type-dependent contexts (non-templates) must compile regardless.
		char local_data;
		void* pointer_data;
	};

public:
	//! \brief Create an empty object.
	KM_RTTI_API object() noexcept;
	KM_RTTI_API object(object&&) noexcept;

	//! \brief Destroy this object and its content.
	KM_RTTI_API ~object();

	//! \brief Determine whether RTTI objects can use local storage for values or not.
	//! \details When local storage is used, no dynamic memory allocation takes place. Whether local
	//! storage is used or not depends on the value type as well (not every type satisfies the
	//! requirements to use local storage).
	//! \return true if local storage is supported, false otherwise.
	static constexpr bool has_local_storage() noexcept;

	//! \brief Create an object that holds a value of the given type, via default-initialization.
	//! \tparam T The value's type.
	//! \return An object holding a value of type T on success; an empty object otherwise.
	template<typename T, std::enable_if_t<std::conjunction_v<
		object_can_hold_value<T>,
		std::is_default_constructible<T>
	>>* = nullptr>
	static object make(default_initialization_tag);

	//! \brief Create an object that holds a value of the given type, via value-initialization.
	//! \tparam T The value's type.
	//! \return An object holding a value of type T on success; an empty object otherwise.
	template<typename T, std::enable_if_t<std::conjunction_v<
		object_can_hold_value<T>,
		std::is_default_constructible<T>
	>>* = nullptr>
	static object make(value_initialization_tag);

	//! \brief Create an object that holds a value of the given type, via copy-initialization from
	//! another value.
	//! \details Copy initialization from a value of volatile type is not allowed.
	//! \tparam T The value's type (usually deduced automatically).
	//! \param t_value The argument value for copy-initialization.
	//! \return An object holding a value of type T on success; an empty object otherwise.
	template<typename T, std::enable_if_t<std::conjunction_v<
		object_can_hold_value<T>,
		std::is_copy_constructible<T>
	>>* = nullptr>
	static object make(copy_initialization_tag, T const& t_value);

	//! \brief Create an object that holds a value of the given type, via move-initialization from
	//! another value.
	//! \details Move initialization from a value of volatile type is not allowed.
	//! \tparam T The value's type (usually deduced automatically).
	//! \param t_value The argument value for move-initialization.
	//! \return An object holding a value of type T on success; an empty object otherwise.
	template<typename T, std::enable_if_t<std::conjunction_v<
		object_can_hold_value<std::remove_reference_t<T>>,
		std::is_rvalue_reference<T&&>,
		std::is_move_constructible<std::remove_reference_t<T>>
	>>* = nullptr>
	static object make(move_initialization_tag, T&& t_value);

	//! \brief Create an object that holds a value of the given type, via native initialization.
	//! \details Native initialization employs a native C++ constructor or aggregate initialization
	//! (if T is an aggregate type). The C++ constructor is not required to be reflected.
	//! \tparam T The value's type.
	//! \param t_args The arguments to forward to the C++ custom constructor or aggregate
	//! initialization.
	//! \return An object holding a value of type T on success; an empty object otherwise.
	template<typename T, typename ...Args, std::enable_if_t<std::conjunction_v<
		object_can_hold_value<T>,
		std::disjunction<std::is_constructible<T, Args...>, is_aggregate_initializable<T, Args...>>
	>>* = nullptr>
	static object make(native_initialization_tag, Args&& ...t_args);

	//! \brief Create an object that holds a reference to another value.
	//! \details The created object inherits the const and volatile qualifiers of the argument value,
	//! if present.
	//! Creation fails if:
	//! - This object is non-empty.
	//! \tparam T The value's type (usually deduced automatically).
	//! \param t_value The value to reference.
	//! \return An object holding a const (potentially cv-qualified) reference to t_value on success;
	//! an empty object otherwise.
	template<typename T, std::enable_if_t<object_can_hold_reference_v<T>>* = nullptr>
	static object make(reference_initialization_tag, T& t_value);

	//! \brief Create an object that holds a const reference to another value.
	//! \details The created object inherits the volatile qualifier of the argument value, if present.
	//! Creation fails if:
	//! - This object is non-empty.
	//! \tparam T The value's type (usually deduced automatically).
	//! \param t_value The value to reference.
	//! \return An object holding a const (potentially volatile) reference to t_value on success; an
	//! empty object otherwise.
	template<typename T, std::enable_if_t<object_can_hold_reference_v<T>>* = nullptr>
	static object make(const_reference_initialization_tag, T const& t_value);

	//! \brief Create an object that holds a volatile reference to another value.
	//! \details The created object inherits the const qualifier of the argument value, if present.
	//! Creation fails if:
	//! - This object is non-empty.
	//! \tparam T The value's type (usually deduced automatically).
	//! \param t_value The value to reference.
	//! \return An object holding a (potentially const) volatile reference to t_value on success; an
	//! empty object otherwise.
	template<typename T, std::enable_if_t<object_can_hold_reference_v<T>>* = nullptr>
	static object make(volatile_reference_initialization_tag, T volatile& t_value);

	//! \brief Create an object that holds a const volatile reference to another value.
	//! \details Creation fails if:
	//! - This object is non-empty.
	//! \tparam T The value's type (usually deduced automatically).
	//! \param t_value The value to reference.
	//! \return An object holding a const volatile reference to t_value on success; an empty object
	//! otherwise.
	template<typename T, std::enable_if_t<object_can_hold_reference_v<T>>* = nullptr>
	static object make(const_volatile_reference_initialization_tag, T const volatile& t_value);

	//! \brief Check if this object is empty (it doesn't contain a value or a reference) or not.
	//! \return true if it's empty; false otherwise.
	bool is_empty() const noexcept;

	//! \brief Get the type of this object's content.
	//! \return A valid type if the object isn't empty; an invalid type otherwise.
	type get_type() const noexcept;

	//! \brief Get the cvr-qualified type of this object's content.
	//! \details If the object holds a value, then the result type won't be reference-qualified.
	//! If the object holds a reference, then the result type will be reference-qualified.
	//! \return A valid (potentially cvr-qualified) type if this object isn't empty; an invalid type
	//! otherwise.
	cvr_type get_cvr_type() const noexcept;

	//! \brief Check if this object's content is const-qualified or not.
	//! \return true if this object's content is const-qualified; false otherwise.
	bool is_const() const noexcept;

	//! \brief Check if this object's content is volatile-qualified or not.
	//! \return true if this object's content is volatile-qualified; false otherwise.
	bool is_volatile() const noexcept;

	//! \brief Check if this object's content is a reference or not.
	//! \return true if this object contains a reference; false otherwise.
	bool is_reference() const noexcept;

	//! \brief Create a value of the given type, via default-initialization.
	//! \details Creation will fail if:
	//! - This object is non-empty.
	//! - The type is not default-constructible.
	//! - The type is not destructible.
	//! \param t_type The type of the value to create.
	//! \return true if the value is successfully created; false otherwise.
	KM_RTTI_API bool create(type t_type, default_initialization_tag);

	//! \brief Create a value of the given type, via value-initialization.
	//! \details Creation will fail if:
	//! - This object is non-empty.
	//! - The type is not default-constructible.
	//! - The type is not destructible.
	//! \param t_type The type of the value to create.
	//! \return true if the value is successfully created; false otherwise.
	KM_RTTI_API bool create(type t_type, value_initialization_tag);

	//! \brief Create a value of the given type, via copy-initialization from another object.
	//! \details Creation will fail if:
	//! - This object is non-empty.
	//! - The argument object's content is volatile-qualified.
	//! - The type is not copy-constructible from the argument object.
	//! - The type is not destructible.
	//! \param t_type The type of the value to create.
	//! \param t_object The argument object for copy initialization.
	//! \return true if the value is successfully created; false otherwise.
	KM_RTTI_API bool create(type t_type, copy_initialization_tag, object const& t_object);

	//! \brief Create a value of the given type, via copy-initialization from another value.
	//! \details Creation will fail if:
	//! - This object is non-empty.
	//! - The argument value is nullptr.
	//! - The type is not copy-constructible.
	//! - The type is not destructible.
	//! \param t_type The type of the value to create.
	//! \param t_value Pointer to a value of type t_type used for copy initialization.
	//! \return true if the value is successfully created; false otherwise.
	KM_RTTI_API bool create(type t_type, copy_initialization_tag, void const* t_value);

	//! \brief Create a value of the given type, via move-initialization from another object.
	//! \details Creation will fail if:
	//! - This object is non-empty.
	//! - The argument object's content is const- or volatile-qualified.
	//! - The type is not move-constructible from the argument object.
	//! - The type is not destructible.
	//! \param t_type The type of the value to create.
	//! \param t_object The argument object for move initialization.
	//! \return true if the value is successfully created; false otherwise.
	KM_RTTI_API bool create(type t_type, move_initialization_tag, object const& t_object);

	//! \brief Create a value of the given type, via move-initialization from another value.
	//! \details Creation will fail if:
	//! - This object is non-empty.
	//! - The argument value is nullptr.
	//! - The type is not move-constructible.
	//! - The type is not destructible.
	//! \param t_type The type of the value to create.
	//! \param t_value Pointer to a value of type t_type used for move initialization.
	//! \return true if the value is successfully created; false otherwise.
	KM_RTTI_API bool create(type t_type, move_initialization_tag, void* t_value);

	//! \brief Create a value of the given type, via invocation of a custom constructor function.
	//! \details Creation will fail if:
	//! - This object is non-empty.
	//! - The type is not constructible from the given arguments (no suitable constructor was found).
	//! - The type is not destructible.
	//! \param t_type The type of the value to create.
	//! \param t_arguments The arguments to forward to the constructor function.
	//! \return true if the value is successfully created; false otherwise.
	KM_RTTI_API bool create(type t_type, custom_initialization_tag, span<object const> t_arguments);

	//! \brief Create a non-const non-volatile reference to another value of the given type.
	//! \details Creation fails if:
	//! - This object is non-empty.
	//! - The argument value is nullptr.
	//! - The type is not an object type.
	//! \param t_type The type of the value to create.
	//! \param t_value Pointer to a value of type t_type to reference.
	//! \return true if the reference is successfully created; false otherwise.
	KM_RTTI_API bool create(type t_type, reference_initialization_tag, void* t_value) noexcept;

	//! \brief Create a reference to another value of the given type.
	//! \details The created object inherits the const and volatile qualifiers of the type, if present.
	//! Creation fails if:
	//! - This object is non-empty.
	//! - The argument value is nullptr.
	//! - The type is not an object type.
	//! \param t_type The type of the value to create; reference qualifiers are ignored.
	//! \param t_value Pointer to a value of type t_type to reference.
	//! \return true if the reference is successfully created; false otherwise.
	KM_RTTI_API bool create(cvr_type t_type, reference_initialization_tag, void* t_value) noexcept;

	//! \brief Create a const non-volatile reference to another value of the given type.
	//! \details Creation fails if:
	//! - This object is non-empty.
	//! - The argument value is nullptr.
	//! - The type is not an object type.
	//! \param t_type The type of the value to create.
	//! \param t_value Pointer to a value of type t_type to reference.
	//! \return true if the reference is successfully created; false otherwise.
	KM_RTTI_API bool create(
		type t_type, const_reference_initialization_tag, void const* t_value) noexcept;

	//! \brief Create a const reference to another value of the given type.
	//! \details The created object inherits the volatile qualifier of the type, if present.
	//! Creation fails if:
	//! - This object is non-empty.
	//! - The argument value is nullptr.
	//! - The type is not an object type.
	//! \param t_type The type of the value to create; const and reference qualifiers are ignored.
	//! \param t_value Pointer to a value of type t_type to reference.
	//! \return true if the reference is successfully created; false otherwise.
	KM_RTTI_API bool create(
		cvr_type t_type, const_reference_initialization_tag, void const* t_value) noexcept;

	//! \brief Create a non-const volatile reference to another value of the given type.
	//! \details Creation fails if:
	//! - This object is non-empty.
	//! - The argument value is nullptr.
	//! - The type is not an object type.
	//! \param t_type The type of the value to create.
	//! \param t_value Pointer to a value of type t_type to reference.
	//! \return true if the reference is successfully created; false otherwise.
	KM_RTTI_API bool create(type t_type, volatile_reference_initialization_tag, void volatile* t_value) noexcept;

	//! \brief Create a volatile reference to another value of the given type.
	//! \details The created object inherits the const qualifier of the type, if present.
	//! Creation fails if:
	//! - This object is non-empty.
	//! - The argument value is nullptr.
	//! - The type is not an object type.
	//! \param t_type The type of the value to create; volatile and reference qualifiers are ignored.
	//! \param t_value Pointer to a value of type t_type to reference.
	//! \return true if the reference is successfully created; false otherwise.
	KM_RTTI_API bool create(
		cvr_type t_type, volatile_reference_initialization_tag, void volatile* t_value) noexcept;

	//! \brief Create a const volatile reference to another value of the given type.
	//! \details Creation fails if:
	//! - This object is non-empty.
	//! - The argument value is nullptr.
	//! - The type is not an object type.
	//! \param t_type The type of the value to create.
	//! \param t_value Pointer to a value of type t_type to reference.
	//! \return true if the reference is successfully created; false otherwise.
	KM_RTTI_API bool create(
		type t_type,
		const_volatile_reference_initialization_tag,
		void const volatile* t_value) noexcept;

	//! \brief Create a const volatile reference to another value of the given type.
	//! \details Creation fails if:
	//! - This object is non-empty.
	//! - The argument value is nullptr.
	//! - The type is not an object type.
	//! \param t_type The type of the value to create; cvr-qualifiers are ignored.
	//! \param t_value Pointer to a value of type t_type to reference.
	//! \return true if the reference is successfully created; false otherwise.
	KM_RTTI_API bool create(
		cvr_type t_type,
		const_volatile_reference_initialization_tag,
		void const volatile* t_value) noexcept;

	//! \brief Create a value of the given type, but don't initialize it.
	//! \details If this function returns true, then the caller is responsible of initializing the
	//! object's value (its storage is accessible via 'get_raw_pointer()'). After the value has been
	//! initialized, the caller MUST call 'set_initialized()' to finalize the creation process;
	//! failing to do so will result in the value not being destroyed when destroy() is called,
	//! causing issues like memory leaks etc. Creation will fail if:
	//! - This object is non-empty.
	//! - The type is not destructible.
	//! \param t_type The type of the value to create.
	//! \return true if the (uninitialized) value is successfully created; false otherwise.
	KM_RTTI_API bool create(type t_type, no_initialization_tag);

	//! \brief Create a value of the given type, via default-initialization.
	//! \details Creation fails if:
	//! - This object is non-empty.
	//! \tparam T The value's type.
	//! \return true if the value is successfully created; false otherwise.
	template<typename T, std::enable_if_t<std::conjunction_v<
		object_can_hold_value<T>,
		std::is_default_constructible<T>
	>>* = nullptr>
	bool create(default_initialization_tag);

	//! \brief Create a value of the given type, via value-initialization.
	//! \details Creation fails if:
	//! - This object is non-empty.
	//! \tparam T The value's type.
	//! \return true if the value is successfully created; false otherwise.
	template<typename T, std::enable_if_t<std::conjunction_v<
		object_can_hold_value<T>,
		std::is_default_constructible<T>
	>>* = nullptr>
	bool create(value_initialization_tag);

	//! \brief Create a value of the given type, via copy-initialization from another value.
	//! \details Copy initialization from a value of volatile type is not allowed. Creation fails if:
	//! - This object is non-empty.
	//! \tparam T The value's type (usually deduced automatically).
	//! \param t_value The argument value for copy-initialization.
	//! \return true if the value is successfully created; false otherwise.
	template<typename T, std::enable_if_t<std::conjunction_v<
		object_can_hold_value<T>,
		std::is_copy_constructible<T>
	>>* = nullptr>
	bool create(copy_initialization_tag, T const& t_value);

	//! \brief Create a value of the given type, via move-initialization from another value.
	//! \details Move initialization from a value of volatile type is not allowed. Creation fails if:
	//! - This object is non-empty.
	//! \tparam T The value's type (usually deduced automatically).
	//! \param t_value The argument value for move-initialization.
	//! \return true if the value is successfully created; false otherwise.
	template<typename T, std::enable_if_t<std::conjunction_v<
		object_can_hold_value<std::remove_reference_t<T>>,
		std::is_rvalue_reference<T&&>,
		std::is_move_constructible<std::remove_reference_t<T>>
	>>* = nullptr>
	bool create(move_initialization_tag, T&& t_value);

	//! \brief Create an value of the given type, via native initialization.
	//! \details Native initialization employs a native C++ constructor or aggregate initialization
	//! (if T is an aggregate type). The C++ constructor is not required to be reflected.
	//! \tparam T The value's type.
	//! \param t_args The arguments to forward to the C++ custom constructor or aggregate
	//! initialization.
	//! \return true if the value is successfully created; false otherwise.
	template<typename T, typename ...Args, std::enable_if_t<std::conjunction_v<
		object_can_hold_value<T>,
		std::disjunction<std::is_constructible<T, Args...>, is_aggregate_initializable<T, Args...>>
	>>* = nullptr>
	bool create(native_initialization_tag, Args&& ...t_args);

	//! \brief Create a reference to another value of the given type.
	//! \details The created object inherits the const and volatile qualifiers of the argument value,
	//! if present. Creation fails if:
	//! - This object is non-empty.
	//! \tparam T The value's type (usually deduced automatically).
	//! \param t_value The value to reference.
	//! \return true if the reference is successfully created; false otherwise.
	template<typename T, std::enable_if_t<object_can_hold_reference_v<T>>* = nullptr>
	bool create(reference_initialization_tag, T& t_value);

	//! \brief Create a const reference to another value of the given type.
	//! \details The created object inherits the volatile qualifier of the argument value, if present.
	//! Creation fails if:
	//! - This object is non-empty.
	//! \tparam T The value's type (usually deduced automatically).
	//! \param t_value The value to reference.
	//! \return true if the reference is successfully created; false otherwise.
	template<typename T, std::enable_if_t<object_can_hold_reference_v<T>>* = nullptr>
	bool create(const_reference_initialization_tag, T const& t_value);

	//! \brief Create a volatile reference to another value of the given type.
	//! \details The created object inherits the const qualifier of the argument value, if present.
	//! Creation fails if:
	//! - This object is non-empty.
	//! \tparam T The value's type (usually deduced automatically).
	//! \param t_value The value to reference.
	//! \return true if the reference is successfully created; false otherwise.
	template<typename T, std::enable_if_t<object_can_hold_reference_v<T>>* = nullptr>
	bool create(volatile_reference_initialization_tag, T volatile& t_value);

	//! \brief Create a const volatile reference to another value of the given type.
	//! \details Creation fails if:
	//! - This object is non-empty.
	//! \tparam T The value's type (usually deduced automatically).
	//! \param t_value The value to reference.
	//! \return true if the reference is successfully created; false otherwise.
	template<typename T, std::enable_if_t<object_can_hold_reference_v<T>>* = nullptr>
	bool create(const_volatile_reference_initialization_tag, T const volatile& t_value);

	//! \brief Destroy this object's content.
	//! \details If the object holds a value, then its destructor will be invoked, then memory will be
	//! freed if it was dynamically allocated. If the object holds a reference, then the reference is
	//! cleared (no destruction or freeing of memory takes place). Destruction fails if:
	//! - This object is empty.
	//! \return true if the content is successfully destroyed; false otherwise.
	KM_RTTI_API bool destroy() noexcept;

	//! \brief Perform copy assignment of this object's content from another object.
	//! \details Assignment fails if:
	//! - This object is empty.
	//! - This object's content is const-qualified or volatile-qualified.
	//! - The argument object's content is volatile-qualified.
	//! - This object's type is not copy-assignable from the argument object.
	//! \param t_object The argument object for copy assignment.
	//! \return true on success; false otherwise.
	KM_RTTI_API bool assign(copy_initialization_tag, object const& t_object) const;

	//! \brief Perform copy assignment of this object's content from another value.
	//! \details Assignment fails if:
	//! - This object is empty.
	//! - This object's content is const-qualified or volatile-qualified.
	//! - The argument value is nullptr.
	//! - This object's type is not copy-assignable.
	//! \param t_value Pointer to a value of the same type as this object's content, used for
	//! copy-assignment.
	//! \return true on success; false otherwise.
	KM_RTTI_API bool assign(copy_initialization_tag, void const* t_value) const;

	//! \brief Perform move assignment of this object's content from another object.
	//! \details Assignment fails if:
	//! - This object is empty.
	//! - This object's content is const-qualified or volatile-qualified.
	//! - The argument object's content is const-qualified or volatile-qualified.
	//! - This object's type is not move-assignable from the argument object.
	//! \param t_object The argument object for move assignment.
	//! \return true on success; false otherwise.
	KM_RTTI_API bool assign(move_initialization_tag, object const& t_object) const;

	//! \brief Perform move assignment of this object's content from another value.
	//! \details Assignment fails if:
	//! - This object is empty.
	//! - This object's content is const-qualified or volatile-qualified.
	//! - The argument value is nullptr.
	//! - This object's type is not move-assignable.
	//! \param t_value Pointer to a value of the same type as this object's content, used for
	//! move-assignment.
	//! \return true on success; false otherwise.
	KM_RTTI_API bool assign(move_initialization_tag, void* t_value) const noexcept;

	//! \brief Create an object that holds a value of the same type as this object's type, via
	//! copy-initialization from this object's content.
	//! \details Copy fails if:
	//! - This object is empty.
	//! - This object's content is volatile-qualified.
	//! - This object's type is not copy-constructible.
	//! \return An object holding a value of the same type as this object's type on success; an empty
	//! object otherwise.
	KM_RTTI_API object copy() const;

	//! \brief Create an object that holds a value of the same type as this object's type, via
	//! move-initialization from this object's content.
	//! \details Move fails if:
	//! - This object is empty.
	//! - This object's content is const-qualified or volatile-qualified.
	//! - This object's type is not move-constructible.
	//! \return An object holding a value of the same type as this object's type on success; an empty
	//! object otherwise.
	KM_RTTI_API object move() const;

	//! \brief Create an object that holds a reference to this object's content.
	//! \details If this object's content is cv-qualified, then these qualifiers are applied to the
	//! result. Reference fails if:
	//! - This object is empty.
	//! \return An object holding a (potentially cv-qualified) reference to this object's content on
	//! success; an empty object otherwise.
	KM_RTTI_API object reference() const noexcept;

	//! \brief Create an object that holds a const reference to this object's content.
	//! \details If this object's content is volatile-qualified, then the qualifier is applied to the
	//! result. Reference fails if:
	//! - This object is empty.
	//! \return An object holding a const (potentially volatile-qualified) reference to this object's
	//! content on success; an empty object otherwise.
	KM_RTTI_API object const_reference() const noexcept;

	//! \brief Create an object that holds a volatile reference to this object's content.
	//! \details If this object's content is const-qualified, then the qualifier is applied to the
	//! result. Reference fails if:
	//! - This object is empty.
	//! \return An object holding a (potentially const-qualified) volatile reference to this object's
	//! content on success; an empty object otherwise.
	KM_RTTI_API object volatile_reference() const noexcept;

	//! \brief Create an object that holds a const volatile reference to this object's content.
	//! \details Reference fails if:
	//! - This object is empty.
	//! \return An object holding a const volatile reference to this object's content on success; an
	//! empty object otherwise.
	KM_RTTI_API object const_volatile_reference() const noexcept;

	//! \brief Perform upcasting of this object's content to the given target type.
	//! \details Upcasting to non-reference type yields a copy of the value.
	//! Upcasting to a type different than the object's type (ignoring cvr-qualifiers) is supported
	//! only for class types. If the target type is cv-qualified, then those qualifiers are applied to
	//! the result. Upcast fails if:
	//! - This object is empty.
	//! - The target type is volatile non-reference.
	//! - The target type is non-reference, and the target type is not copy-constructible.
	//! - The target type is reference, and its const and volatile qualifiers are incompatible with
	//!   this object's qualifiers.
	//! - The target type is different than this object's type (ignoring cvr-qualifiers), and this
	//!   object's content is volatile-qualified.
	//! - The target type is different than this object's type (ignoring cvr-qualifiers), and this
	//!   object's type is not a class type.
	//! - The target type is different than this object's type (ignoring cvr-qualifiers), and the
	//!   target type is not a base class of this object's type.
	//! \param t_type The target type.
	//! \return An object that contains this object's content upcasted to t_type on success; an empty
	//! object otherwise.
	KM_RTTI_API object upcast(cvr_type t_type) const;

	//! \brief Perform upcasting of this object's content to the given target type.
	//! \details Upcasting to non-reference type yields a copy of the value.
	//! Upcasting to a type different than the object's type (ignoring cvr-qualifiers) is supported
	//! only for class types. If the target type is cv-qualified, then those qualifiers are applied to
	//! the result. Upcast fails if:
	//! - This object is empty.
	//! - The target type is volatile non-reference.
	//! - The target type is non-reference, and the target type is not copy-constructible.
	//! - The target type is reference, and its const and volatile qualifiers are incompatible with
	//!   this object's qualifiers.
	//! - The target type is different than this object's type (ignoring cvr-qualifiers), and this
	//!   object's content is volatile-qualified.
	//! - The target type is different than this object's type (ignoring cvr-qualifiers), and this
	//!   object's type is not a class type.
	//! - The target type is different than this object's type (ignoring cvr-qualifiers), and the
	//!   target type is not a base class of this object's type.
	//! \tparam T The target type.
	//! \return An object that contains this object's content upcasted to T on success; an empty
	//! object otherwise.
	template<typename T, std::enable_if_t<object_can_hold_reference_v<T>>* = nullptr>
	object upcast() const;

	//! \brief Perform a conversion of this object's content to the given target type.
	//! \details Converting constructors and conversion operators will be used to perform the
	//! conversion, with converting constructors being preferred over conversion operators. Conversion
	//! to non-reference type is guaranteed to yield a value and not a reference; if a conversion
	//! operator that yields a reference is used, then a copy or a move of the operator's result will
	//! be performed, depending on the kind of reference. Conversion to reference type may yield
	//! either a value or reference, depending on the function used to perform the conversion;
	//! however, conversion to non-const lvalue reference type is guaranteed to yield a reference,
	//! because temporary value materialization is not allowed. If the target type is cv-qualified,
	//! then those qualifiers are applied to the result. Conversion fails if:
	//! - This object is empty.
	//! - The target type is volatile non-reference.
	//! - No suitable converting constructor or conversion operator to the target type is found.
	//! - The target type is non-reference, the conversion operator used yields a reference, and a
	//!   value cannot be created from that reference.
	//! \param t_type The target type.
	//! \return An object that contains this object's content converted to t_type on success; an empty
	//! object otherwise.
	KM_RTTI_API object convert(cvr_type t_type) const;

	//! \brief Perform a conversion of this object's content to the given target type.
	//! \details Converting constructors and conversion operators will be used to perform the
	//! conversion, with converting constructors being preferred over conversion operators. Conversion
	//! to non-reference type is guaranteed to yield a value and not a reference; if a conversion
	//! operator that yields a reference is used, then a copy or a move of the operator's result will
	//! be performed, depending on the kind of reference. Conversion to reference type may yield
	//! either a value or reference, depending on the function used to perform the conversion;
	//! however, conversion to non-const lvalue reference type is guaranteed to yield a reference,
	//! because temporary value materialization is not allowed. If the target type is cv-qualified,
	//! then those qualifiers are applied to the result. Conversion fails if:
	//! - This object is empty.
	//! - The target type is volatile non-reference.
	//! - No suitable converting constructor or conversion operator to the target type is found.
	//! - The target type is non-reference, the conversion operator used yields a reference, and a
	//!   value cannot be created from that reference.
	//! \tparam T The target type.
	//! \return An object that contains this object's content converted to T on success; an empty
	//! object otherwise.
	template<typename T, std::enable_if_t<object_can_hold_value_v<T>>* = nullptr>
	object convert() const;

	//! \brief Perform a cast of this object's content to the given target type.
	//! \details Upcasting is attempted first, and if it fails, then conversion is attempted.
	//! If the target type is cv-qualified, then those qualifiers are applied to the result.
	//! The cast operation is similar to C++ implicit cast, and it's used for casting actual arguments
	//! to the formal argument type during RTTI function calls. Cast fails if:
	//! - Both upcasting and conversion to the target type fail.
	//! \param t_type The target type.
	//! \return An object that contains this object's content casted to T on success; an empty object
	//! otherwise.
	KM_RTTI_API object cast(cvr_type t_type) const;

	//! \brief Perform a cast of this object's content to the given target type.
	//! \details Upcasting is attempted first, and if it fails, then conversion is attempted.
	//! If the target type is cv-qualified, then those qualifiers are applied to the result.
	//! The cast operation is similar to C++ implicit cast, and it's used for casting actual arguments
	//! to the formal argument type during RTTI function calls. Cast fails if:
	//! - Both upcasting and conversion to the target type fail.
	//! \tparam T The target type.
	//! \return An object that contains this object's content casted to T on success; an empty object
	//! otherwise.
	template<typename T, std::enable_if_t<std::conditional_t<
		std::is_reference_v<T>,
		object_can_hold_reference<T>,
		object_can_hold_value<T>
	>::value>* = nullptr>
	object cast() const;

	//! \brief Check if this object's content can be casted (via 'cast()') to the given target type.
	//! \param t_type The target type.
	//! \return true if the object's content can be casted to t_type; false otherwise.
	KM_RTTI_API bool can_cast(cvr_type t_type) const;

	//! \brief Check if this object's content can be casted (via 'cast()') to the given target type.
	//! \tparam T The target type.
	//! \return true if the object's content can be casted to t_type; false otherwise.
	template<typename T, std::enable_if_t<std::conditional_t<
		std::is_reference_v<T>,
		object_can_hold_reference<T>,
		object_can_hold_value<T>
	>::value>* = nullptr>
	bool can_cast() const;

	//! \brief Dereference this object's pointer content.
	//! \details Dereference fails if:
	//! - This object's type is not a dereferenceable pointer type.
	//! - This object's content is volatile-qualified.
	//! \return An object holding a (potentially cv-qualified) reference to this object's pointer
	//! content's pointee on success; an empty object otherwise.
	KM_RTTI_API object dereference() const;

	//! \brief Access a member variable of this object's content.
	//! \details If the member variable is non-static, then the const qualifier of this object is
	//! applied to the result.
	//! Member access fails if:
	//! - This object's type is not a class type.
	//! - This object's content is volatile-qualified.
	//! - Neither this object's type nor its base classes have a member variable with the given name.
	//! \param t_member_variable_name Name of the member variable to access.
	//! \return An object holding a (potentially cv-qualified) reference to the member variable on
	//! success; an empty object otherwise.
	KM_RTTI_API object access(const_string_view t_member_variable_name) const;

	//! \brief Invoke a member function on this object's content.
	//! \details If it's a static member function, then this object's content is not used during the
	//! function invocation.
	//! Member function invocation fails if:
	//! - This object is empty.
	//! - Couldn't find a suitable non-static member function with the given name that is compatible
	//!   with this object's qualifiers and that accepts the given arguments.
	//! - Couldn't find a suitable static member function with the given name that accepts the given
	//!   arguments.
	//! \param t_member_function_name The member function's name.
	//! \param t_arguments The function arguments.
	//! \return An valid optional holding the return value of the function as object (an empty object
	//! if the function's return type is void) on success; an empty optional otherwise.
	KM_RTTI_API std::optional<object> invoke(
		const_string_view t_member_function_name, span<object const> t_arguments) const;

	//! \brief Invoke a member function on this object's content.
	//! \details If it's a static member function, then this object's content is not used during the
	//! function invocation.
	//! Member function invocation fails if:
	//! - This object is empty.
	//! - Couldn't find a suitable non-static member function with the given name that is compatible
	//!   with this object's qualifiers and that accepts the given arguments.
	//! - Couldn't find a suitable static member function with the given name that accepts the given
	//!   arguments.
	//! \param t_member_function_name The member function's name.
	//! \param t_arguments The function arguments.
	//! \param t_return_value RTTI object where the function's return value will be created and
	//! initialized on success (it will be left empty if the function's return type is void); on
	//! failure, the object is left in an unspecified but valid state.
	//! \return An valid optional holding the return value of the function as object (an empty object
	//! if the function's return type is void) on success; an empty optional otherwise.
	//! \return true if the function invocation succeeded; false otherwise.
	KM_RTTI_API bool invoke(
		const_string_view t_member_function_name,
		span<object const> t_arguments,
		object& t_return_value) const;

	//! \brief Set this object's content as const.
	//! \note This method has no effect if this object is empty.
	KM_RTTI_API void set_const() noexcept;

	//! \brief Set this object's content as volatile.
	//! \note This method has no effect if this object doesn't hold a reference (volatile is not
	//! supported for values).
	KM_RTTI_API void set_volatile() noexcept;

	//! \brief Set this object's value as initialized.
	//! \warning This method MUST be called after create(no_initialization_tag) to complete the
	//! creation of the object's value.
	KM_RTTI_API void set_initialized() noexcept;

	//! \brief Get a type-erased pointer to this object's content.
	//! \details This method will fail if:
	//! - This object is empty.
	//! - This object's content is const-qualified or volatile-qualified.
	//! \return A type-erased pointer to this object's content on success; nullptr otherwise.
	KM_RTTI_API void* get_raw_pointer() const noexcept;

	//! \brief Get a type-erased pointer to the value stored inside this object.
	//! \details This method will fail if:
	//! - This object is empty.
	//! - This object's content is volatile-qualified.
	//! \return A type-erased pointer to this object's content on success; nullptr otherwise.
	KM_RTTI_API void const* get_raw_const_pointer() const noexcept;

	//! \brief Get a type-erased pointer to the value stored inside this object.
	//! \details This method will fail if:
	//! - This object is empty.
	//! - This object's content is const-qualified.
	//! \return A type-erased pointer to this object's content on success; nullptr otherwise.
	KM_RTTI_API void volatile* get_raw_volatile_pointer() const noexcept;

	//! \brief Get a type-erased pointer to the value stored inside this object.
	//! \details This method will fail if:
	//! - This object is empty.
	//! \return A type-erased pointer to this object's content on success; nullptr otherwise.
	KM_RTTI_API void const volatile* get_raw_const_volatile_pointer() const noexcept;

	KM_RTTI_API object& operator=(object&&) noexcept;

private:
	bool _is_local() const noexcept;
	bool _is_uninitialized() const noexcept;
	void* _get_data() const noexcept;
	bool _allocate(type t_type);
	void _deallocate() noexcept;
	template<typename InitializationTag, typename ...Args>
	bool _create_value(InitializationTag, type t_type, Args&&... t_arguments);
	bool _create_reference(type t_type, value_traits t_reference_traits, void* t_object) noexcept;
	void _move_from(object&& t_object) noexcept;
	object _self_cast(cvr_type t_qualifiers, bool t_dont_move) const;
	object _upcast(cvr_type t_type) const;
	object _convert(cvr_type t_type) const;

private:
	storage<local_storage_size, local_storage_alignment> m_storage;
	type m_type;
	value_traits m_traits;
};

}

#include "object.inl"
