//!
//! \file   km/rtti/serialization/interface.inl
//! \author KanjiMachine
//! \brief  Serialization of RTTI interfaces.
//!

#pragma once

#include "interface.h"

// km.serialization
#include <km/serialization/archive.h>
#include <km/serialization/traits.h>

#include "object.h"

namespace km::rtti
{

template<typename T>
void save(serialization::archive& t_archive, interface<T> const& t_object)
{
	t_archive(t_object.get_object());
}

template<typename T>
void restore(serialization::archive& t_archive, interface<T>& t_object)
{
	object interface_object;
	t_archive(interface_object);
	t_object.reset(std::move(interface_object));
}

namespace serialization
{

namespace detail_interface
{

//! \brief Decorator class that serializes only the value of an RTTI interface.
template<typename T>
class _content_only
{
public:
	explicit _content_only(interface<T> const& t_interface) noexcept :
		m_interface{ t_interface }
	{
	}

	void serialize(archive& t_archive)
	{
		t_archive(content_only(m_interface.get_object()));
	}

private:
	interface<T> const& m_interface;
};

}

template<typename T>
auto content_only(interface<T> const& t_object) noexcept
{
	return detail_object::_content_only{ t_object };
}

}

}

template<typename T>
KM_SERIALIZATION_TRANSPARENT_DECORATOR_TEMPLATE((km::rtti::serialization::detail_interface::_content_only<T>))
