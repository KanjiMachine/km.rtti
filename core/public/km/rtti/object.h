//!
//! @file   km/rtti/object.h
//! @author KanjiMachine
//! @brief  Type-erased object container.
//!

#pragma once

// C++
#include <optional>
#include <type_traits>
#include <utility>

// km.common
#include <km/bit_mask.h>
#include <km/span.h>
#include <km/string_view.h>

#include "tags.h"
#include "type.h"

namespace km::rtti
{
class function;
}

namespace km::rtti
{

//! @brief Type-erased object container.
//! Support for volatile is limited to references only.
//! @todo Fill the description.
class KM_RTTI_API object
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
	//! @brief Object traits.
	enum class trait : std::size_t
	{
		//! No traits.
		none = 0,
		//! The object's data is stored in the local storage.
		local = bit_sz(0),
		//! The object is const.
		is_const = bit_sz(1),
		//! The object is volatile.
		is_volatile = bit_sz(2),
		//! The object is a reference.
		is_reference = bit_sz(3),
		//! The object hasn't been initialized yet.
		uninitialized = bit_sz(4)
	};
	KM_DEFINE_CLASS_BIT_MASK_TYPE(traits, trait)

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
	object();
	object(object const&);
	object(object&&);
	~object();

	//! @brief Determine whether object can use local storage for values.
	//! This is a compile-time setting.
	//! @return true if local storage is supported, false otherwse.
	static constexpr bool has_local_storage() { return (local_storage_size > 0); }

	//! @brief Construct an object of the given type with default-initialization.
	//! @tparam T The type of the value to create.
	//! @return An object holding a value of type T on success; an empty object otherwise.
	template<typename T, typename = std::enable_if_t<std::is_default_constructible_v<T>>>
	static object make_default();

	//! @brief Construct an object of the given type with value-initialization.
	//! @tparam T The type of the value to create.
	//! @return An object holding a value of type T on success; an empty object otherwise.
	template<typename T, typename = std::enable_if_t<std::is_default_constructible_v<T>>>
	static object make_value();

	//! @brief Construct an object of the given type with copy-initialization from another object of the same type.
	//! Copy construction from volatile values is not supported.
	//! @tparam T The type of the value to create (usually deduced automatically).
	//! @param t_other The object from which the value will be copy-constructed.
	//! @return An object holding a value of type T on success; an empty object otherwise.
	template<typename T, typename = std::enable_if_t<std::is_copy_constructible_v<T> && !std::is_volatile_v<T>>>
	static object make_copy(T const& t_other);

	//! @brief Construct an object of the given type with move-initialization from another object of the same type.
	//! Move construction from volatile values is not supported.
	//! @tparam T The type of the value to create (usually deduced automatically).
	//! @param t_other The object from which the value will be move-constructed.
	//! @return An object holding a value of type T on success; an empty object otherwise.
	template<typename T, typename = std::enable_if_t<std::is_rvalue_reference_v<T&&> && std::is_move_constructible_v<std::remove_reference_t<T>> && !std::is_volatile_v<std::remove_reference_t<T>>>>
	static object make_move(T&& t_other);

	//! @brief Create a reference to a given object.
	//! If the object is cv-qualified, then the reference will inherit those qualifiers.
	//! @tparam T The type of the reference to create (usually deduced automatically).
	//! @param t_object The object to reference.
	//! @return An object holding a (potentially cv-qualified) reference to a value of type T on success; an empty object otherwise.
	template<typename T>
	static object make_reference(T& t_object);

	//! @brief Create a const reference to a given object.
	//! If the object is volatile, then the reference will be also volatile.
	//! @tparam T The type of the reference to create (usually deduced automatically).
	//! @param t_object The object to reference.
	//! @return An object holding a const (potentially volatile) reference to a value of type T on success; an empty object otherwise.
	template<typename T>
	static object make_const_reference(T const& t_object);

	//! @brief Create a volatile reference to a given object.
	//! If the object is const, then the reference will be also const.
	//! @tparam T The type of the reference to create (usually deduced automatically).
	//! @param t_object The object to reference.
	//! @return An object holding a (potentially const) volatile reference to a value of type T on success; an empty object otherwise.
	template<typename T>
	static object make_volatile_reference(T volatile& t_object);

	//! @brief Create a const volatile reference to a given object.
	//! @tparam T The type of the reference to create (usually deduced automatically).
	//! @param t_object The object to reference.
	//! @return An object holding a const volatile reference to a value of type T on success; an empty object otherwise.
	template<typename T>
	static object make_const_volatile_reference(T const volatile& t_object);

	bool is_empty() const { return !m_type.is_valid(); }

	type get_type() const { return m_type; }

	cvr_type get_cvr_type() const { return cvr_type{ m_type, is_const(), is_volatile(), is_reference() }; }

	bool is_const() const { return m_traits & trait::is_const; }

	bool is_volatile() const { return m_traits & trait::is_volatile; }

	bool is_reference() const { return m_traits & trait::is_reference; }

	void* cast(type t_type) const;

	void const* cast_const(type t_type) const;

	void volatile* cast_volatile(type t_type) const;

	void const volatile* cast_const_volatile(type t_type) const;

	template<typename T>
	T* cast() const;

	//! @brief Construct an object of the given type with default-initialization.
	//! @return true if the object was successfully created, false otherwise.
	bool create(default_initialization_tag, type t_type);

	//! @brief Construct an object of the given type with value-initialization.
	//! @return true if the object was successfully created, false otherwise.
	bool create(value_initialization_tag, type t_type);

	//! @brief Construct an object of the given type with copy-initialization from another object of the same type.
	//! @return true if the object was successfully created, false otherwise.
	bool create(copy_initialization_tag, type t_type, void const* t_other);

	//! @brief Construct an object of the given type with move-initialization from another object of the same type.
	//! @return true if the object was successfully created, false otherwise.
	bool create(move_initialization_tag, type t_type, void* t_other);

	//! @brief Construct an object of the given type by invoking a custom constructor function.
	//! @return true if the object was successfully created, false otherwise.
	bool create(custom_initialization_tag, type t_type, span<object const> t_args);

	//! @brief Construct a non-const non-volatile reference to an object of the given type.
	//! @return true if the object was successfully created, false otherwise.
	bool create(reference_initialization_tag, type t_type, void* t_object);

	//! @brief Construct a const non-volatile reference to an object of the given type.
	//! @return true if the object was successfully created, false otherwise.
	bool create(const_reference_initialization_tag, type t_type, void const* t_object);

	//! @brief Construct a non-const volatile reference to an object of the given type.
	//! @return true if the object was successfully created, false otherwise.
	bool create(volatile_reference_initialization_tag, type t_type, void volatile* t_object);

	//! @brief Construct a const volatile reference to an object of the given type.
	//! @return true if the object was successfully created, false otherwise.
	bool create(const_volatile_reference_initialization_tag, type t_type, void const volatile* t_object);

	//! @brief Allocate storage for a value of the given type, but don't initialize it.
	//! If the call succeeds, then it's the responsibility of the caller to construct a value of the correct type
	//! on the storage (accessible via cast(get_type())) and call set_initialized() on this object afterwards.
	//! It's possible that this function doesn't perform any actual memory allocation upon success (e.g. if it uses local storage).
	//! @param t_type The type of the object for which storage will be allocated.
	//! @return true on success; false otherwise.
	bool create(no_initialization_tag, type t_type);

	//! @brief Construct an object of type T with default-initialization.
	//! @return true if the object was successfully created, false otherwise.
	template<typename T, typename = std::enable_if_t<std::is_default_constructible_v<T>>>
	bool create(default_initialization_tag);

	//! @brief Construct an object of type T with value-initialization.
	//! @return true if the object was successfully created, false otherwise.
	template<typename T, typename = std::enable_if_t<std::is_default_constructible_v<T>>>
	bool create(value_initialization_tag);

	//! @brief Construct an object of type T with copy-initialization from another object of the same type.
	//! copy construction from volatile values is not supported.
	//! @return true if the object was successfully created, false otherwise.
	template<typename T, typename = std::enable_if_t<std::is_copy_constructible_v<T> && !std::is_volatile_v<T>>>
	bool create(copy_initialization_tag, T const& t_other);

	//! @brief Construct an object of type T with move-initialization from another object of the same type.
	//! move construction from volatile values is not supported.
	//! @return true if the object was successfully created, false otherwise.
	template<typename T, typename = std::enable_if_t<std::is_rvalue_reference_v<T&&> && std::is_move_constructible_v<std::remove_reference_t<T>> && !std::is_volatile_v<std::remove_reference_t<T>>>>
	bool create(move_initialization_tag, T&& t_other);

	//! @brief Construct a reference to an object of type T.
	//! If T is cv-qualified, then the reference will inherit those qualifiers.
	//! @return true if the object was successfully created, false otherwise.
	template<typename T>
	bool create(reference_initialization_tag, T& t_object);

	//! @brief Construct a const reference to an object of type T.
	//! If T is volatile, then the reference will be also volatile.
	//! @return true if the object was successfully created, false otherwise.
	template<typename T>
	bool create(const_reference_initialization_tag, T const& t_object);

	//! @brief Construct a volatile reference to an object of type T.
	//! If T is const, then the reference will be also const.
	//! @return true if the object was successfully created, false otherwise.
	template<typename T>
	bool create(volatile_reference_initialization_tag, T volatile& t_object);

	//! @brief Construct a const volatile reference to an object of type T.
	//! @return true if the object was successfully created, false otherwise.
	template<typename T>
	bool create(const_volatile_reference_initialization_tag, T const volatile& t_object);

	//! @brief Destroy the current object.
	//! @return true if the object was successfully destroyed; false otherwise.
	bool destroy();

	//! @brief Convert this object to another object of a specific type.
	//! Converting constructors and conversion operators will be used to perform the conversion,
	//! with the former taking precedence over the latter in case of multiple conversion paths.
	//! Converting to the same type as the source object's actual type produces a copy of the source object.
	//! @param t_type The type to convert this object to.
	//! @return An object of type t_type if there is a conversion path
	//! to t_type and the conversion was successful; an empty object otherwise.
	object convert(type t_type) const;

	//! @brief Convert this object to another object of a specific type.
	//! Converting constructors and conversion operators will be used to perform the conversion,
	//! with the former taking precedence over the latter in case of multiple conversion paths.
	//! Converting to the same type as the source object's actual type produces a copy of the source object.
	//! @tparam T The type to convert this object to.
	//! @return An object of type t_type if there is a conversion path
	//! to t_type and the conversion was successful; an empty object otherwise.
	template<typename T>
	object convert() const;

	//! @brief Perform copy assignment onto this object's value from another object.
	//! Both values MUST have the same type and the type must be copy assignable.
	//! This value MUST be non-const. Assigning to and from volatile values is NOT supported.
	//! @return true on success; false otherwise.
	bool assign(copy_initialization_tag, object const& t_other) const;

	//! @brief Perform move assignment onto this object's value from another object.
	//! Both values MUST have the same type and the type must be move assignable.
	//! Both values MUST be non-const. Assigning to and from volatile values is NOT supported.
	//! @return true on success; false otherwise.
	bool assign(move_initialization_tag, object const& t_other) const;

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
	//! @return An optional containing the return value of the function as object on success; an empty optional otherwise.
	//! If the function is actually a method (with a void return value) then the object stored in the optional will be invalid on success, but the optional itself will be non-empty.
	std::optional<object> invoke(const_string_view t_member_function_name, span<object const> t_arguments) const;

	//! @brief Set this object's value as const.
	void set_const();

	//! @brief Set this object's value storage as initialized.
	//! This method must be called after create(no_initialization_tag, ...) to complete the construction of the object's value.
	void set_initialized();

	object& operator=(object const&);
	object& operator=(object&&);

private:
	bool is_local() const;
	bool is_uninitialized() const { return m_traits & trait::uninitialized; }
	void* get_data() const;
	bool allocate(type t_type);
	void copy_from(object const& t_object);
	void move_from(object&& t_object);

private:
	storage<local_storage_size, local_storage_alignment> m_storage;
	type m_type;
	traits m_traits;
};

}

#include "object.inl"
