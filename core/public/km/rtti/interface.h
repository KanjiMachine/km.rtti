//!
//! @file   km/rtti/interface.h
//! @author KanjiMachine
//! @brief  Typed interface container.
//!

#pragma once

#include "object.h"
#include "type.h"

namespace km::rtti
{

//! @brief Typed interface container.
//! This container can be used in order to have direct access to the value stored in an object through a specific base type.
//! Only class types can be used with this container.
template<typename T>
class interface
{
	static_assert(!std::is_reference_v<T> && traits::object_can_hold_reference_v<T>, "T must be a (non-reference) object type.");

public:
	//! @brief Create an empty interface.
	interface();
	interface(interface const&);
	interface(interface&&);

	//! @brief Convert an object into a typed interface.
	//! @param t_object The object.
	interface(object const& t_object);

	//! @brief Convert an object into a typed interface.
	//! @param t_object The object.
	interface(object&& t_object);

	//! @brief Convert a typed interface into another typed interface with a different type.
	//! @param t_other The interface to convert.
	template<typename U>
	interface(interface<U> const& t_other);

	//! @brief Convert a typed interface into another typed interface with a different type.
	//! @param t_other The interface to convert.
	template<typename U>
	interface(interface<U>&& t_other);

	~interface();

	//! @brief Check whether this interface is valid or not.
	//! An invalid interface can still contain a valid object (non-empty); however such object is not compatible with the interface's type.
	//! @return true if it's valid; false otherwise.
	bool is_valid() const { return m_value != nullptr; }

	//! @brief Get the interface's actual type.
	//! The type matches the internal object's type only if the interface is valid.
	//! @return The interface's actual type if this interface is valid; an invalid type otherwise.
	type get_type() const;

	//! @brief Get the interface's actual cvr-qualified type.
	//! The type matches the internal object's cvr-qualified type only if the interface is valid.
	//! @return The interface's actual cvr-qualified type if this interface is valid; an invalid type otherwise.
	cvr_type get_cvr_type() const;

	//! @brief Access the internal object.
	//! @return The object owned by this interface.
	object const& get_object() const { return m_object; }

	//! @brief Access the interface object.
	//! Calling this function causes undefined behaviour if the interface is not valid.
	//! @return The interface object.
	T& get_value() const { return *m_value; }

	//! @brief Get a pointer to the interface object.
	//! @return A pointer to the interface object if the interface is valid; nullptr otherwise.
	T* get_pointer() const { return m_value; }

	//! @brief Clear the content of this interface.
	//! @return The object previously owned by the interface.
	object reset();

	//! @brief Assign a new object to this interface.
	//! @param t_object The new object that will be assigned to the interface.
	//! @return The object previously owned by the interface.
	object reset(object const& t_object);

	//! @brief Assign a new object to this interface.
	//! @param t_object The new object that will be assigned to the interface.
	//! @return The object previously owned by the interface.
	object reset(object&& t_object);

	interface& operator=(interface const&);
	interface& operator=(interface&&);

	//! @brief Assign a new object to this typed interface.
	//! @param t_object The object to wrap into an interface.
	//! @return this.
	interface& operator=(object const& t_object);

	//! @brief Assign a new object to this typed interface.
	//! @param t_object The object to wrap into an interface.
	//! @return this.
	interface& operator=(object&& t_object);

	//! @brief Assign a typed interface to another typed interface with a different type.
	//! @param t_other The interface to assign.
	//! @return this.
	template<typename U>
	interface& operator=(interface<U> const& t_other);

	//! @brief Assign a typed interface to another typed interface with a different type.
	//! @param t_other The interface to assign.
	//! @return this.
	template<typename U>
	interface& operator=(interface<U>&& t_other);

	T& operator*() const { return get_value(); }
	T* operator->() const { return get_pointer(); }
	explicit operator bool() const { return is_valid(); }

private:
	//! @brief Update the internal interface object pointer from the object itself.
	void _update();

private:
	//! @brief The object owned by this interface.
	object m_object;

	//! @brief Typed pointer to the object; if it's nullptr then the interface is invalid.
	T* m_value;
};

}

#include "interface.inl"
