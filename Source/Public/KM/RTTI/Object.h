//!
//! @file   KM/RTTI/Object.h
//! @author KanjiMachine
//! @brief  Type-erased object container.
//!

#pragma once

#include "Tags.h"
#include "Type.h"

// KM.Common
#include <KM/BitMask.h>
#include <KM/Span.h>

// C++
#include <optional>
#include <type_traits>
#include <utility>

namespace km::rtti
{
class Function;
}

namespace km::rtti
{
//! @brief Type-erased object container.
//! Support for volatile is limited to references only.
//! @todo Fill the description.
class KM_RTTI_API Object
{
public:
	//! @brief Size of Object's local storage.
	//! A bigger value allows to allocate bigger objects in place (if alignment requirements are met),
	//! which means less heap allocations at the cost of an increased size of Object.
	//! Using a value of 0 disables local storage (all the objects will be allocated on the heap).
	//! @note Changing this value breaks binary compatibility, so be careful.
	static constexpr std::size_t kLocalStorageSize{
#ifdef KM_OBJECT_LOCAL_STORAGE_SIZE
		KM_OBJECT_LOCAL_STORAGE_SIZE
#else
		sizeof(void*)
#endif
	};

	//! @brief Alignment requirements for Object's local storage.
	//! This value must be a power of 2 and cannot be smaller than sizeof(void*).
	//! Usually this value matches kLocalStorageSize, but it's possible to use a different value for
	//! different alignment requirements; increasing this value too much might increase the size of
	//! Object, but at the same time it allows types with bigger alignment requirements to fit into
	//! local storage.
	//! This value is irrelevant if kLocalStorageSize is 0.
	//! @note Changing this value breaks binary compatibility, so be careful.
	static constexpr std::size_t kLocalStorageAlignment{ (kLocalStorageSize == 0) ? 0 : (
#ifdef KM_OBJECT_LOCAL_BUFFER_ALIGNMENT
		KM_OBJECT_LOCAL_BUFFER_ALIGNMENT
#else
		std::max(kLocalStorageSize, sizeof(void*))
#endif
	)};

	static_assert((kLocalStorageSize == 0) || ((kLocalStorageAlignment >= sizeof(void*)) && ((kLocalStorageAlignment & (kLocalStorageAlignment - 1)) == 0)), "kLocalStorageAlignment must must be a power of 2 and cannot be smaller than sizeof(void*).");

private:
	//! @brief Object traits.
	enum class ETrait : std::size_t
	{
		None           = 0,        //!< No traits.
		Local          = bitsz(0), //!< The object's data is stored in the local storage.
		Const          = bitsz(1), //!< The object is const.
		Volatile       = bitsz(2), //!< The object is volatile.
		Reference      = bitsz(3), //!< The object is a reference.
		Uninitialized  = bitsz(4)  //!< The object hasn't been initialized yet.
	};
	KM_DEFINE_CLASS_BITMASK_TYPE(Traits, ETrait)

	template<std::size_t LocalStorageSize, std::size_t LocalStorageAlignment>
	union Storage
	{
		// mutable is required in order to access and modify local storage from const methods,
		// as const-ness for Object only applies to the value's identity, not the value itself.
		mutable unsigned char localData[LocalStorageSize] alignas(LocalStorageAlignment);
		void* pData;
	};

	template<std::size_t LocalStorageAlignment>
	union Storage<0, LocalStorageAlignment>
	{
		//! Unused, but still required in order for code to compile, because discarded if constexpr
		//! blocks in non-type-dependent contexts (non-templates) must compile regardless.
		char localData;
		void* pData;
	};

public:
	Object();
	Object(Object const&);
	Object(Object&&);
	~Object();

	Object& operator=(Object const&);
	Object& operator=(Object&&);

	//! @brief Determine whether Object can use local storage for values.
	//! This is a compile-time setting.
	//! @return true if local storage is supported, false otherwse.
	static constexpr bool HasLocalStorage() { return (kLocalStorageSize > 0); }

	//! @brief Construct an object of the given type with default-initialization.
	//! @tparam T The type of the value to create.
	//! @return An object holding a value of type T on success; an empty object otherwise.
	template<typename T, typename = std::enable_if_t<std::is_default_constructible_v<T>>>
	static Object MakeDefault();

	//! @brief Construct an object of the given type with value-initialization.
	//! @tparam T The type of the value to create.
	//! @return An object holding a value of type T on success; an empty object otherwise.
	template<typename T, typename = std::enable_if_t<std::is_default_constructible_v<T>>>
	static Object MakeValue();

	//! @brief Construct an object of the given type with copy-initialization from another object of the same type.
	//! Copy construction from volatile values is not supported.
	//! @tparam T The type of the value to create (usually deduced automatically).
	//! @param t_other The object from which the value will be copy-constructed.
	//! @return An object holding a value of type T on success; an empty object otherwise.
	template<typename T, typename = std::enable_if_t<std::is_copy_constructible_v<T> && !std::is_volatile_v<T>>>
	static Object MakeCopy(T const& t_other);

	//! @brief Construct an object of the given type with move-initialization from another object of the same type.
	//! Move construction from volatile values is not supported.
	//! @tparam T The type of the value to create (usually deduced automatically).
	//! @param t_other The object from which the value will be move-constructed.
	//! @return An object holding a value of type T on success; an empty object otherwise.
	template<typename T, typename = std::enable_if_t<std::is_rvalue_reference_v<T&&> && std::is_move_constructible_v<std::remove_reference_t<T>> && !std::is_volatile_v<std::remove_reference_t<T>>>>
	static Object MakeMove(T&& t_other);

	//! @brief Create a reference to a given object.
	//! If the object is cv-qualified, then the reference will inherit those qualifiers.
	//! @tparam T The type of the reference to create (usually deduced automatically).
	//! @param t_object The object to reference.
	//! @return An object holding a (potentially cv-qualified) reference to a value of type T on success; an empty object otherwise.
	template<typename T>
	static Object MakeReference(T& t_object);

	//! @brief Create a const reference to a given object.
	//! If the object is volatile, then the reference will be also volatile.
	//! @tparam T The type of the reference to create (usually deduced automatically).
	//! @param t_object The object to reference.
	//! @return An object holding a const (potentially volatile) reference to a value of type T on success; an empty object otherwise.
	template<typename T>
	static Object MakeConstReference(T const& t_object);

	//! @brief Create a volatile reference to a given object.
	//! If the object is const, then the reference will be also const.
	//! @tparam T The type of the reference to create (usually deduced automatically).
	//! @param t_object The object to reference.
	//! @return An object holding a (potentially const) volatile reference to a value of type T on success; an empty object otherwise.
	template<typename T>
	static Object MakeVolatileReference(T volatile& t_object);

	//! @brief Create a const volatile reference to a given object.
	//! @tparam T The type of the reference to create (usually deduced automatically).
	//! @param t_object The object to reference.
	//! @return An object holding a const volatile reference to a value of type T on success; an empty object otherwise.
	template<typename T>
	static Object MakeConstVolatileReference(T const volatile& t_object);

	bool IsEmpty() const { return !m_type.IsValid(); }

	Type    GetType()    const { return m_type; }
	CvrType GetCvrType() const { return CvrType{ m_type, IsConst(), IsVolatile(), IsReference() }; }

	bool IsConst() const     { return m_traits & ETrait::Const; }
	bool IsVolatile() const  { return m_traits & ETrait::Volatile; }
	bool IsReference() const { return m_traits & ETrait::Reference; }

	void*                Cast(Type t_type) const;
	void const*          ConstCast(Type t_type) const;
	void volatile*       VolatileCast(Type t_type) const;
	void const volatile* ConstVolatileCast(Type t_type) const;

	template<typename T>
	T* Cast() const;

	//! @brief Construct an object of the given type with default-initialization.
	//! @return true if the object was successfully created, false otherwise.
	bool Create(DefaultConstructTag, Type t_type);

	//! @brief Construct an object of the given type with value-initialization.
	//! @return true if the object was successfully created, false otherwise.
	bool Create(ValueConstructTag, Type t_type);

	//! @brief Construct an object of the given type with copy-initialization from another object of the same type.
	//! @return true if the object was successfully created, false otherwise.
	bool Create(CopyConstructTag, Type t_type, void const* t_pOther);

	//! @brief Construct an object of the given type with move-initialization from another object of the same type.
	//! @return true if the object was successfully created, false otherwise.
	bool Create(MoveConstructTag, Type t_type, void* t_pOther);

	//! @brief Construct an object of the given type by invoking a custom constructor function.
	//! @return true if the object was successfully created, false otherwise.
	bool Create(CustomConstructTag, Type t_type, km::Span<Object const> t_args);

	//! @brief Construct a non-const non-volatile reference to an object of the given type.
	//! @return true if the object was successfully created, false otherwise.
	bool Create(ReferenceConstructTag, Type t_type, void* t_pObject);

	//! @brief Construct a const non-volatile reference to an object of the given type.
	//! @return true if the object was successfully created, false otherwise.
	bool Create(ConstReferenceConstructTag, Type t_type, void const* t_pObject);

	//! @brief Construct a non-const volatile reference to an object of the given type.
	//! @return true if the object was successfully created, false otherwise.
	bool Create(VolatileReferenceConstructTag, Type t_type, void volatile* t_pObject);

	//! @brief Construct a const volatile reference to an object of the given type.
	//! @return true if the object was successfully created, false otherwise.
	bool Create(ConstVolatileReferenceConstructTag, Type t_type, void const volatile* t_pObject);

	//! @brief Allocate storage for a value of the given type, but don't initialize it.
	//! If the call succeeds, then it's the responsibility of the caller to construct a value of the correct type
	//! on the storage (accessible via Cast(GetType())) and call SetInitialized() on this object afterwards.
	//! It's possible that this function doesn't perform any actual memory allocation upon success (e.g. if it uses local storage).
	//! @param t_type The type of the object for which storage will be allocated.
	//! @return true on success; false otherwise.
	bool Create(UninitializedConstructTag, Type t_type);

	//! @brief Construct an object of type T with default-initialization.
	//! @return true if the object was successfully created, false otherwise.
	template<typename T, typename = std::enable_if_t<std::is_default_constructible_v<T>>>
	bool Create(DefaultConstructTag);

	//! @brief Construct an object of type T with value-initialization.
	//! @return true if the object was successfully created, false otherwise.
	template<typename T, typename = std::enable_if_t<std::is_default_constructible_v<T>>>
	bool Create(ValueConstructTag);

	//! @brief Construct an object of type T with copy-initialization from another object of the same type.
	//! Copy construction from volatile values is not supported.
	//! @return true if the object was successfully created, false otherwise.
	template<typename T, typename = std::enable_if_t<std::is_copy_constructible_v<T> && !std::is_volatile_v<T>>>
	bool Create(CopyConstructTag, T const& t_other);

	//! @brief Construct an object of type T with move-initialization from another object of the same type.
	//! Move construction from volatile values is not supported.
	//! @return true if the object was successfully created, false otherwise.
	template<typename T, typename = std::enable_if_t<std::is_rvalue_reference_v<T&&> && std::is_move_constructible_v<std::remove_reference_t<T>> && !std::is_volatile_v<std::remove_reference_t<T>>>>
	bool Create(MoveConstructTag, T&& t_other);

	//! @brief Construct a reference to an object of type T.
	//! If T is cv-qualified, then the reference will inherit those qualifiers.
	//! @return true if the object was successfully created, false otherwise.
	template<typename T>
	bool Create(ReferenceConstructTag, T& t_object);

	//! @brief Construct a const reference to an object of type T.
	//! If T is volatile, then the reference will be also volatile.
	//! @return true if the object was successfully created, false otherwise.
	template<typename T>
	bool Create(ConstReferenceConstructTag, T const& t_object);

	//! @brief Construct a volatile reference to an object of type T.
	//! If T is const, then the reference will be also const.
	//! @return true if the object was successfully created, false otherwise.
	template<typename T>
	bool Create(VolatileReferenceConstructTag, T volatile& t_object);

	//! @brief Construct a const volatile reference to an object of type T.
	//! @return true if the object was successfully created, false otherwise.
	template<typename T>
	bool Create(ConstVolatileReferenceConstructTag, T const volatile& t_object);

	//! @brief Destroy the current object.
	//! @return true if the object was successfully destroyed; false otherwise.
	bool Destroy();

	//! @brief Convert this object to another object of a specific type.
	//! Converting constructors and conversion operators will be used to perform the conversion,
	//! with the former taking precedence over the latter in case of multiple conversion paths.
	//! Converting to the same type as the source object's actual type produces a copy of the source object.
	//! @param t_destinationType The type to convert this object to.
	//! @return An object of type t_destinationType if there is a conversion path
	//! to t_destinationType and the conversion was successful; an empty object otherwise.
	Object Convert(Type t_destinationType) const;

	//! @brief Convert this object to another object of a specific type.
	//! Converting constructors and conversion operators will be used to perform the conversion,
	//! with the former taking precedence over the latter in case of multiple conversion paths.
	//! Converting to the same type as the source object's actual type produces a copy of the source object.
	//! @tparam T The type to convert this object to.
	//! @return An object of type t_destinationType if there is a conversion path
	//! to t_destinationType and the conversion was successful; an empty object otherwise.
	template<typename T>
	Object Convert() const;

	//! @brief Perform copy assignment onto this object's value from another object.
	//! Both values MUST have the same type and the type must be copy assignable.
	//! This value MUST be non-const. Assigning to and from volatile values is NOT supported.
	//! @return true on success; false otherwise.
	bool Assign(CopyConstructTag, Object const& t_other) const;

	//! @brief Perform move assignment onto this object's value from another object.
	//! Both values MUST have the same type and the type must be move assignable.
	//! Both values MUST be non-const. Assigning to and from volatile values is NOT supported.
	//! @return true on success; false otherwise.
	bool Assign(MoveConstructTag, Object const& t_other) const;

	//! @brief Create an object obtained by copy construction from this object's value.
	//! Copy construction from volatile values is not supported.
	//! @return An object containing a copy of this value on success; an empty object otherwise.
	Object Copy() const;

	//! @brief Create an object obtained by move construction from this object's value.
	//! Move construction from volatile values is not supported.
	//! @return An object containing this value's moved state on success; an empty object otherwise.
	Object Move() const;

	//! @brief Create an object holding a reference to this object's value.
	//! If this value is cv-qualified, the the reference will inherit those qualifiers.
	//! @return A (potentially cv-qualified) reference to this object on success; an empty object otherwise.
	Object Reference() const;
	
	//! @brief Create an object holding a const reference to this object's value.
	//! If this value is volatile, the the reference will be also volatile.
	//! @return A const (potentially volatile) reference to this object on success; an empty object otherwise.
	Object ConstReference() const;

	//! @brief Create an object holding a volatile reference to this object's value.
	//! If this value is const, the the reference will be also const.
	//! @return A (potentially const) volatile reference to this object on success; an empty object otherwise.
	Object VolatileReference() const;

	//! @brief Create an object holding a const volatile reference to this object's value.
	//! @return A const volatile reference to this object on success; an empty object otherwise.
	Object ConstVolatileReference() const;

	//! @brief Dereference this pointer object.
	//! Some pointer types might not support dereferencing (e.g. pointers to function).
	//! @return A (potentially cv-qualified) reference to the pointee on success; an empty object otherwise.
	Object Dereference() const;

	//! @brief Access a member variable of this object's value.
	//! If the member variable is non-static, then the cv-qualifiers of this object will be added to the reference.
	//! @param t_memberVariableName The member variable's name.
	//! @return An object containing a (potentially const) reference to the member variable on success; an empty object otherwise.
	Object Access(std::string_view t_memberVariableName) const;

	//! @brief Invoke a member function on this object's value.
	//! @param t_memberFunctionName The member function's name.
	//! @param t_arguments The function arguments.
	//! @return An optional containing the return value of the function as object on success; an empty optional otherwise.
	//! If the function is actually a method (with a void return value) then the object stored in the optional will be invalid on success, but the optional itself will be non-empty.
	std::optional<Object> Invoke(std::string_view t_memberFunctionName, km::Span<Object const> t_arguments) const;

	//! @brief Set this object's value as const.
	void SetConst();

	//! @brief Set this object's value storage as initialized.
	//! This method must be called after Create(UninitializedConstructTag, ...) to complete the construction of the object's value.
	void SetInitialized();

private:
	bool IsLocal() const;
	bool IsUninitialized() const { return m_traits & ETrait::Uninitialized; }

	void* GetData() const;

	bool Allocate(Type t_type);
	void CopyFrom(Object const& t_object);
	void MoveFrom(Object&& t_object);

private:
	Storage<kLocalStorageSize, kLocalStorageAlignment> m_storage;
	Type   m_type;
	Traits m_traits;
};
}

#include "Object.inl"
