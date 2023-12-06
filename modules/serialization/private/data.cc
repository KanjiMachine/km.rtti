//!
//! @file   data.cc
//! @author KanjiMachine
//! @brief  Data definitions used by RTTI serialization.
//!

#include "data.h"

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

void rebuild_id_map()
{
	id_map::get_instance().rebuild();
}

}
