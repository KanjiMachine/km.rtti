//!
//! \file   km/rtti/interface.h
//! \author KanjiMachine
//! \brief  Typed interface container (RTTI interface).
//!

#pragma once

#include "object.h"
#include "type.h"

// km.common
#include <km/macro_utils.h>

namespace km::rtti
{

//! \brief Typed interface container (RTTI interface).
//! \details RTTI interfaces provide convenient access to the contained object's value through one of its base classes (which must be known at compile-time).
//! RTTI interfaces store an RTTI object internally, which is then upcasted to the interface's type.
//! RTTI interfaces are not copyable in the C++ sense, because they store and RTTI object.
template<typename T>
class interface
{
	KM_NO_COPY(interface)

	static_assert(!std::is_reference_v<T> && object_can_hold_reference_v<T>, "T must be a (non-reference) object type.");

public:
	//! \brief Create an empty interface.
	interface() noexcept;

	interface(interface&&);
	interface(object&& t_object);
	template<typename U>
	interface(interface<U>&& t_other);
	~interface();

	//! \brief Check whether this interface holds a value or not.
	//! \details An empty interface is always invalid, but the opposite is not always true.
	//! \return true if it's empty; false otherwise.
	bool is_empty() const noexcept { return m_object.is_empty(); }

	//! \brief Check whether this interface is valid or not.
	//! \details A valid interface contains an object whose value can be upcasted to the interface's type.
	//! An invalid interface can still be non-empty.
	//! \return true if it's valid; false otherwise.
	bool is_valid() const noexcept { return m_value != nullptr; }

	//! \brief Get the interface's actual type.
	//! \details The type matches the internal object's type only if the interface is valid.
	//! \return The interface's actual type if this interface is valid; an invalid type otherwise.
	type get_type() const noexcept;

	//! \brief Get the interface's actual cvr-qualified type.
	//! \details The type matches the internal object's cvr-qualified type only if the interface is valid.
	//! \return The interface's actual cvr-qualified type if this interface is valid; an invalid type otherwise.
	cvr_type get_cvr_type() const noexcept;

	//! \brief Access the internal object.
	//! \return The object owned by this interface.
	object const& get_object() const noexcept { return m_object; }

	//! \brief Access the interface's value.
	//! \note Precondition: The interface is valid.
	//! \return The interface object.
	T& get_value() const noexcept { return *m_value; }

	//! \brief Get a pointer to the interface's value.
	//! \return A pointer to the interface's value if the interface is valid; nullptr otherwise.
	T* get_pointer() const noexcept { return m_value; }

	//! \brief Reset the content of this interface.
	//! \return The RTTI object previously owned by this interface.
	object reset() noexcept;

	//! \brief Assign a new RTTI object to this interface.
	//! \param t_object The new RTTI object that will be assigned to the interface.
	//! \return The RTTI object previously owned by this interface.
	object reset(object&& t_object);

	interface& operator=(interface&&);
	interface& operator=(object&& t_object);
	template<typename U>
	interface& operator=(interface<U>&& t_other);
	T& operator*() const noexcept { return get_value(); }
	T* operator->() const noexcept{ return get_pointer(); }
	explicit operator bool() const noexcept { return is_valid(); }

private:
	void _update();

private:
	object m_object;
	T* m_value;
};

}

#include "interface.inl"
