//!
//! @file   km/rtti/interface.inl
//! @author KanjiMachine
//! @brief  Typed interface container (RTTI interface).
//!

#pragma once

#include "interface.h"

namespace km::rtti
{

template<typename T>
interface<T>::interface() noexcept :
	m_object{},
	m_value{}
{
}

template<typename T>
interface<T>::interface(interface&& t_other) :
	m_object{ t_other.reset() },
	m_value{}
{
	_update();
}

template<typename T>
interface<T>::interface(object&& t_object) :
	m_object{ std::move(t_object) },
	m_value{}
{
	_update();
}

template<typename T>
template<typename U>
interface<T>::interface(interface<U>&& t_other) :
	m_object{ t_other.reset() },
	m_value{}
{
	_update();
}

template<typename T>
interface<T>::~interface()
{
}

template<typename T>
type interface<T>::get_type() const noexcept
{
	if (m_value)
	{
		return m_object.get_type();
	}
	return {};
}

template<typename T>
cvr_type interface<T>::get_cvr_type() const noexcept
{
	if (m_value)
	{
		return m_object.get_cvr_type();
	}
	return {};
}

template<typename T>
object interface<T>::reset() noexcept
{
	m_value = nullptr;
	object result = std::move(m_object);
	m_object.destroy();
	return result;
}

template<typename T>
object interface<T>::reset(object&& t_object)
{
	object previous_object = std::exchange(m_object, std::move(t_object));
	_update();
	return previous_object;
}

template<typename T>
interface<T>& interface<T>::operator=(interface&& t_other)
{
	if (this != &t_other)
	{
		reset(t_other.reset());
	}

	return *this;
}

template<typename T>
interface<T>& interface<T>::operator=(object&& t_object)
{
	reset(std::move(t_object));
	return *this;
}

template<typename T>
template<typename U>
interface<T>& interface<T>::operator=(interface<U>&& t_other)
{
	reset(t_other.reset());
}

//! @brief Update the internal interface object pointer from the object itself.
template<typename T>
void interface<T>::_update()
{
	object const interface_reference = m_object.upcast<T&>();
	if constexpr (std::is_volatile_v<T>)
	{
		if constexpr (std::is_const_v<T>)
		{
			m_value = static_cast<T*>(interface_reference.get_raw_const_volatile_pointer());
		}
		else
		{
			m_value = static_cast<T*>(interface_reference.get_raw_volatile_pointer());
		}
	}
	else
	{
		if constexpr (std::is_const_v<T>)
		{
			m_value = static_cast<T*>(interface_reference.get_raw_const_pointer());
		}
		else
		{
			m_value = static_cast<T*>(interface_reference.get_raw_pointer());
		}
	}
}

}
