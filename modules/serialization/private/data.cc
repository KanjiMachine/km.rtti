//!
//! @file   data.cc
//! @author KanjiMachine
//! @brief  Data definitions used by RTTI serialization.
//!

#include "data.h"

// C++
#include <utility>

// km.rtti
#include <km/rtti/object.h>

// km.serialization
#include <km/serialization/error.h>

#include "id_map.h"

namespace km::rtti::serialization
{

id::id(km::uuid const& t_uuid) noexcept :
	m_uuid{ t_uuid }
{
	if (!m_uuid.is_random())
	{
		m_uuid = uuid::nil();
	}
	_invalidate_id_map();
}

id::id(id&& t_other) noexcept :
	m_uuid{ std::move(t_other.m_uuid) }
{
}

id::~id()
{
	_invalidate_id_map();
}

id& id::operator=(id&& t_other) noexcept
{
	if (this != &t_other)
	{
		_invalidate_id_map();
		m_uuid == std::move(t_other.m_uuid);
	}
	return *this;
}

//! @brief Invalidate the ID map, but only if this serialization ID is valid.
void id::_invalidate_id_map() noexcept
{
	if (m_uuid != uuid::nil())
	{
		id_map::get_instance().invalidate();
	}
}

proxy::proxy(function_type t_function) noexcept :
	m_function{ t_function }
{
}

proxy::proxy(proxy&& t_other) noexcept :
	m_function{ std::exchange(t_other.m_function, nullptr) }
{
}

proxy& proxy::operator=(proxy&& t_other) noexcept
{
	if (this != &t_other)
	{
		m_function = std::exchange(t_other.m_function, nullptr);
	}
	return *this;
}

void proxy::operator()(archive& t_archive, object const& t_object) const
{
	if (m_function)
	{
		void* value = nullptr;
		if (t_archive.is_input())
		{
			value = t_object.get_raw_pointer();
		}
		else
		{
			value = const_cast<void*>(t_object.get_raw_const_pointer());
		}
		if (value)
		{
			m_function(t_archive, value, t_object.get_type());
			return;
		}

		throw runtime_error{
			t_archive,
			"Failed to serialize value of RTTI object; the object is either empty or has incompatible cv-qualifiers'.",
		};
	}

	throw logic_error{
		t_archive,
		"Failed to serialize value of RTTI object; this proxy is invalid."
	};
}

void rebuild_id_map()
{
	id_map::get_instance().rebuild();
}

}
