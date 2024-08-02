//!
//! \file   km/rtti/vector.inl
//! \author KanjiMachine
//! \brief  Type-erased dynamic array (RTTI vector).
//!

#pragma once

#include "vector.h"

#include "system.h"

namespace km::rtti
{

template<typename T, std::enable_if_t<traits::vector_can_hold_value_v<T>>*>
vector::vector(traits::type_identity<T>) :
	vector{ query_cvr_type<T>() }
{
}

inline bool vector::is_valid() const noexcept
{
	return m_type.is_valid();
}

inline type vector::get_element_type() const noexcept
{
	return m_type;
}

inline cvr_type vector::get_element_cvr_type() const noexcept
{
	return cvr_type{ m_type, is_const(), false, false, false };
}

template<typename T, std::enable_if_t<traits::vector_can_hold_value_v<T>>*>
inline bool vector::set_element_type()
{
	return set_element_type(query_type<T>());
}

template<typename T, std::enable_if_t<traits::vector_can_hold_value_v<T>>*>
inline bool vector::set_element_cvr_type()
{
	return set_element_cvr_type(query_cvr_type<T>());
}

inline bool vector::is_const() const noexcept
{
	return m_traits.has(values_trait::is_const);
}

inline bool vector::is_empty() const noexcept
{
	return (m_size == 0);
}

inline bool vector::empty() const noexcept
{
	return is_empty();
}

inline std::size_t vector::get_size() const noexcept
{
	return m_size;
}

inline std::size_t vector::size() const noexcept
{
	return get_size();
}

inline std::size_t vector::get_capacity() const noexcept
{
	return m_capacity;
}

inline std::size_t vector::capacity() const noexcept
{
	return get_capacity();
}

inline vector::iterator vector::begin() const noexcept
{
	return { *this, 0 };
}

inline vector::iterator vector::end() const noexcept
{
	return { *this, get_size() };
}

inline vector::const_iterator vector::cbegin() const noexcept
{
	return { *this, 0 };
}

inline vector::const_iterator vector::cend() const noexcept
{
	return { *this, get_size() };
}

inline vector::reverse_iterator vector::rbegin() const noexcept
{
	return std::make_reverse_iterator(end());
}

inline vector::reverse_iterator vector::rend() const noexcept
{
	return std::make_reverse_iterator(begin());
}

inline vector::const_reverse_iterator vector::crbegin() const noexcept
{
	return std::make_reverse_iterator(cend());
}

inline vector::const_reverse_iterator vector::crend() const noexcept
{
	return std::make_reverse_iterator(cbegin());
}

inline vector::iterator::iterator(vector const& t_vector, std::size_t t_index) noexcept :
	m_vector{ &t_vector },
	m_index{ t_index }
{
}

inline vector::iterator::iterator(iterator&& t_other) noexcept :
	m_vector{ std::exchange(t_other.m_vector, nullptr) },
	m_index{ std::exchange(t_other.m_index, 0) }
{
}

inline vector::iterator& vector::iterator::operator=(iterator&& t_other) noexcept
{
	if (this != &t_other)
	{
		m_vector = std::exchange(t_other.m_vector, nullptr);
		m_index = std::exchange(t_other.m_index, 0);
	}
	return *this;
}

inline bool vector::iterator::operator==(iterator const& t_other) const noexcept
{
	return (m_vector == t_other.m_vector) && (m_index == t_other.m_index);
}

inline bool vector::iterator::operator!=(iterator const& t_other) const noexcept
{
	return !(*this == t_other);
}

inline vector::iterator vector::iterator::operator+(difference_type t_value) const noexcept
{
	return iterator{ *m_vector, static_cast<std::size_t>(m_index + t_value) };
}

inline vector::iterator& vector::iterator::operator++() noexcept
{
	return operator+=(1);
}

inline vector::iterator vector::iterator::operator++(int) noexcept
{
	iterator old_this = *this;
	++m_index;
	return old_this;
}

inline vector::iterator& vector::iterator::operator+=(difference_type t_value) noexcept
{
	m_index += t_value;
	return *this;
}

inline vector::iterator::difference_type vector::iterator::operator-(iterator t_other) const noexcept
{
	return m_index - t_other.m_index;
}

inline vector::iterator vector::iterator::operator-(difference_type t_value) const noexcept
{
	return iterator{ *m_vector, static_cast<std::size_t>(m_index - t_value) };
}

inline vector::iterator& vector::iterator::operator--() noexcept
{
	return operator-=(1);
}

inline vector::iterator vector::iterator::operator--(int) noexcept
{
	iterator old_this = *this;
	--m_index;
	return old_this;
}

inline vector::iterator& vector::iterator::operator-=(difference_type t_value) noexcept
{
	m_index -= t_value;
	return *this;
}

inline vector::iterator::reference vector::iterator::operator*() const noexcept
{
	return m_vector->access_element(m_index);
}

inline vector::iterator::pointer vector::iterator::operator->() const noexcept
{
	return operator*();
}

inline vector::const_iterator::const_iterator(iterator const& t_it) noexcept :
	iterator{ t_it }
{
}

inline vector::const_iterator::const_iterator(iterator&& t_it) noexcept :
	iterator{ std::move(t_it) }
{
}

inline vector::const_iterator::const_iterator(const_iterator&& t_other) noexcept :
	iterator{ std::move(t_other) }
{
}

inline vector::const_iterator& vector::const_iterator::operator=(const_iterator&& t_other) noexcept
{
	iterator::operator=(std::move(t_other));
	return *this;
}

inline vector::const_iterator& vector::const_iterator::operator=(iterator const& t_other) noexcept
{
	iterator::operator=(t_other);
	return *this;
}

inline vector::const_iterator& vector::const_iterator::operator=(iterator&& t_other) noexcept
{
	iterator::operator=(std::move(t_other));
	return *this;
}

inline bool vector::const_iterator::operator==(const_iterator const& t_other) const noexcept
{
	return iterator::operator==(t_other);
}

inline bool vector::const_iterator::operator!=(const_iterator const& t_other) const noexcept
{
	return !(*this == t_other);
}

inline vector::const_iterator::pointer vector::const_iterator::operator*() const noexcept
{
	object element = iterator::operator*();
	element.set_const();
	return element;
}

inline vector::const_iterator::reference vector::const_iterator::operator->() const noexcept
{
	return operator*();
}

}
