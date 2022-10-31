//!
//! @file   KM/RTTI/Interface.h
//! @author KanjiMachine
//! @brief  Typed interface container.
//!

#pragma once

#include "Object.h"
#include "Type.h"

namespace km::rtti
{
//! @brief Typed interface container.
//! This container can be used in order to have direct access to the value stored in an Object through a specific base type.
//! Only class types can be used with this container.
template<typename T>
class Interface
{
	static_assert(std::is_class_v<T>, "T must be a (non-reference) class type.");

public:
	//! @brief Create an invalid interface.
	Interface();
	Interface(Interface const&);
	Interface(Interface&&);

	//! @brief Convert an object into a typed interface.
	//! @param t_object The object.
	Interface(Object const& t_object);

	//! @brief Convert an object into a typed interface.
	//! @param t_object The object.
	Interface(Object&& t_object);

	//! @brief Convert a typed interface into another typed interface with a different type.
	//! @param t_other The interface to convert.
	template<typename U>
	Interface(Interface<U> const& t_other);

	//! @brief Convert a typed interface into another typed interface with a different type.
	//! @param t_other The interface to convert.
	template<typename U>
	Interface(Interface<U>&& t_other);

	~Interface();

	//! @brief Check whether this interface is valid or not.
	//! An invalid interface can still contain a valid object; however such object is not compatible with the interface's type.
	//! @return true if it's valid; false otherwise.
	bool IsValid() const { return m_pValue != nullptr; }

	//! @brief Get the interface's actual type.
	//! The type matches the internal object's type only if the interface is valid.
	//! @return The interface's actual type if this interface is valid; an invalid type otherwise.
	Type GetType() const;

	//! @brief Get the interface's actual cvr-qualified type.
	//! The type matches the internal object's cvr-qualified type only if the interface is valid.
	//! @return The interface's actual cvr-qualified type if this interface is valid; an invalid type otherwise.
	CvrType GetCvrType() const;

	//! @brief Access the internal object.
	//! @return The object owned by this interface.
	Object const& GetObject() const { return m_object; }

	//! @brief Access the interface object.
	//! Calling this function causes undefined behaviour if the interface is not valid.
	//! @return The interface object.
	T& GetValue() const { return *m_pValue; }

	//! @brief Get a pointer to the interface object.
	//! @return A pointer to the interface object if the interface is valid; nullptr otherwise.
	T* GetPointer() const { return m_pValue; }

	//! @brief Clear the content of this interface.
	//! @return The object previously owned by the interface.
	Object Reset();

	//! @brief Assign a new object to this interface.
	//! @param t_newObject The new object that will be assigned to the interface.
	//! @return The object previously owned by the interface.
	Object Reset(Object const& t_newObject);

	//! @brief Assign a new object to this interface.
	//! @param t_newObject The new object that will be assigned to the interface.
	//! @return The object previously owned by the interface.
	Object Reset(Object&& t_newObject);

	Interface& operator=(Interface const&);
	Interface& operator=(Interface&&);

	//! @brief Assign a new object to this typed interface.
	//! @param t_object The object to wrap into an interface.
	//! @return this.
	Interface& operator=(Object const& t_object);

	//! @brief Assign a new object to this typed interface.
	//! @param t_object The object to wrap into an interface.
	//! @return this.
	Interface& operator=(Object&& t_object);

	//! @brief Assign a typed interface to another typed interface with a different type.
	//! @param t_other The interface to assign.
	//! @return this.
	template<typename U>
	Interface& operator=(Interface<U> const& t_other);

	//! @brief Assign a typed interface to another typed interface with a different type.
	//! @param t_other The interface to assign.
	//! @return this.
	template<typename U>
	Interface& operator=(Interface<U>&& t_other);

	//! @brief Operator for GetValue().
	T& operator*() const { return GetValue(); }

	//! @brief Operator for GetPointer().
	T* operator->() const { return GetPointer(); }

	//! @brief Operator for IsValid().
	explicit operator bool() const { return IsValid(); }

private:
	//! @brief Update the internal interface object pointer from the object itself.
	void Update();

private:
	//! @brief The object owned by this interface.
	Object m_object;
	//! @brief Typed pointer to the object; if it's nullptr then the interface is invalid.
	T* m_pValue;
};
}

#include "Interface.inl"
