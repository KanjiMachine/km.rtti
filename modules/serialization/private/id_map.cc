//!
//! \file   id_map.h
//! \author KanjiMachine
//! \brief  ID -> RTTI identifier map for input serialization.
//!

#include "id_map.h"

// km.common
#include <km/format_string.h>

// km.rtti
#include <km/rtti/assert.h>
#include <km/rtti/data.h>

#include "data.h"

namespace km::rtti::serialization
{

id_map::id_map() noexcept :
	m_is_valid{ false },
	m_types_by_id{},
	m_variables_by_id{},
	m_functions_by_id{}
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

variable id_map::find_variable(uuid const& t_serialization_id)
{
	rebuild();
	auto const it = m_variables_by_id.find(t_serialization_id);
	if (it != m_variables_by_id.cend())
	{
		return it->second;
	}
	return variable::invalid();
}

function id_map::find_function(uuid const& t_serialization_id)
{
	rebuild();
	auto const it = m_functions_by_id.find(t_serialization_id);
	if (it != m_functions_by_id.cend())
	{
		return it->second;
	}
	return function::invalid();
}

void id_map::invalidate() noexcept
{
	if (m_is_valid)
	{
		m_is_valid = false;
		m_types_by_id.clear();
		m_variables_by_id.clear();
		m_functions_by_id.clear();
	}
}

void id_map::rebuild()
{
	if (!m_is_valid)
	{
		for (type t : global_registry::get_types())
		{
			_add_type(t);
			std::size_t const variables_count = t.get_variables_count();
			for (std::size_t i = 0; i < variables_count; ++i)
			{
				_add_variable(t.get_variable(i));
			}
			std::size_t const functions_count = t.get_functions_count();
			for (std::size_t i = 0; i < functions_count; ++i)
			{
				_add_function(t.get_function(i));
			}
		}
		for (variable v : global_registry::get_variables())
		{
			_add_variable(v);
		}
		for (function f : global_registry::get_functions())
		{
			_add_function(f);
		}
		m_is_valid = true;
	}
}

void id_map::_add_type(type t_type)
{
	id const* serialization_id = query_data<id>(t_type);
	if (serialization_id)
	{
		uuid const& serialization_uuid = *serialization_id;
		if (serialization_uuid != uuid::nil())
		{
			[[maybe_unused]] auto const [it, emplace_successful] = m_types_by_id.try_emplace(serialization_uuid, t_type);
			KM_RTTI_ASSERT(
				emplace_successful,
				"Cannot map the serialization ID '%s' to the type '" KM_FMT_STRING_VIEW "', because it's already mapped to the type '" KM_FMT_STRING_VIEW "'.",
				serialization_uuid.to_string().c_str(),
				KM_FMTARG_STRING_VIEW(t_type.get_name()),
				KM_FMTARG_STRING_VIEW(it->second.get_name())
			);
		}
	}
}

void id_map::_add_variable(variable t_variable)
{
	id const* serialization_id = query_data<id>(t_variable);
	if (serialization_id)
	{
		uuid const& serialization_uuid = *serialization_id;
		if (serialization_uuid != uuid::nil())
		{
			[[maybe_unused]] auto const [it, emplace_successful] = m_variables_by_id.try_emplace(serialization_uuid, t_variable);
			KM_RTTI_ASSERT(
				emplace_successful,
				"Cannot map the serialization ID '%s' to the variable '" KM_FMT_STRING_VIEW "', because it's already mapped to the variable '" KM_FMT_STRING_VIEW "'.",
				serialization_uuid.to_string().c_str(),
				KM_FMTARG_STRING_VIEW(t_variable.get_name()),
				KM_FMTARG_STRING_VIEW(it->second.get_name())
			);
		}
	}
}

void id_map::_add_function(function t_function)
{
	id const* serialization_id = query_data<id>(t_function);
	if (serialization_id)
	{
		uuid const& serialization_uuid = *serialization_id;
		if (serialization_uuid != uuid::nil())
		{
			[[maybe_unused]] auto const [it, emplace_successful] = m_functions_by_id.try_emplace(serialization_uuid, t_function);
			KM_RTTI_ASSERT(
				emplace_successful,
				"Cannot map the serialization ID '%s' to the function '" KM_FMT_STRING_VIEW "', because it's already mapped to the function '" KM_FMT_STRING_VIEW "'.",
				serialization_uuid.to_string().c_str(),
				KM_FMTARG_STRING_VIEW(t_function.get_name()),
				KM_FMTARG_STRING_VIEW(it->second.get_name())
			);
		}
	}
}

}
