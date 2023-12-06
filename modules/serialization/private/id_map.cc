//!
//! @file   id_map.h
//! @author KanjiMachine
//! @brief  ID -> RTTI identifier map for input serialization.
//!

#include "id_map.h"

// km.common
#include <km/format_string.h>

// km.rtti
#include <km/rtti/assert.h>
#include <km/rtti/system.h>

namespace km::rtti::serialization
{

id_map::id_map() noexcept :
	m_is_valid{ false },
	m_types_by_id{}
{
}

id_map& id_map::get_instance() noexcept
{
	static id_map instance;
	return instance;
}

type id_map::find_type(uuid const& t_serialization_id)
{
	rebuild();
	auto const it = m_types_by_id.find(t_serialization_id);
	if (it != m_types_by_id.cend())
	{
		return it->second;
	}
	return type::invalid();
}

void id_map::invalidate() noexcept
{
	if (m_is_valid)
	{
		m_is_valid = false;
		m_types_by_id.clear();
	}
}

void id_map::rebuild()
{
	if (!m_is_valid)
	{
		for (type t : global_registry::get_types())
		{
			id const* serialization_id = query_data<id>(t);
			if (serialization_id)
			{
				uuid const& serialization_uuid = *serialization_id;
				if (serialization_uuid != uuid::nil())
				{
					[[maybe_unused]] auto const [ it, emplace_successful ] = m_types_by_id.try_emplace(serialization_uuid, t);
					KM_RTTI_ASSERT(
						emplace_successful,
						"Cannot map the serialization ID '%s' to the type '" KM_FMT_STRING_VIEW "', because it's already mapped to the type '" KM_FMT_STRING_VIEW "'.",
						serialization_uuid.to_string().c_str(),
						KM_FMTARG_STRING_VIEW(t.get_name()),
						KM_FMTARG_STRING_VIEW(it->second.get_name())
					);
				}
			}
		}
		m_is_valid = true;
	}
}

}
