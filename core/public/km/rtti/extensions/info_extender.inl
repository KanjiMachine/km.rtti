//!
//! \file   km/rtti/extensions/info_extender.inl
//! \author KanjiMachine
//! \brief  Info extension mechanism.
//!

#pragma once

#include "info_extender.h"

// C++
#include <new>

#include "../object.h"

namespace km::rtti::extensions
{

template<typename DataDefinition, typename ...Arguments, std::enable_if_t<is_data_definition_constructible_with_arguments_v<DataDefinition, Arguments... >>*>
bool info_extender::add_data(Arguments&& ...t_arguments)
{
	using data_type = typename DataDefinition::data_type;

	if (m_info == nullptr)
	{
		return false;
	}

	// Construct the data object in place.
	type const data_object_type = query_type<data_type>();
	object object;
	if (!object.create(no_initialization, data_object_type))
	{
		return false;
	}

	void* const data_object = object.get_raw_pointer();
	if (data_object == nullptr)
	{
		return false;
	}

	if constexpr (std::is_aggregate_v<data_type>)
	{
		::new (data_object) data_type{ std::forward<Arguments>(t_arguments)... };
	}
	else
	{
		::new (data_object) data_type(std::forward<Arguments>(t_arguments)...);
	}
	object.set_initialized();

	return add_custom_data(DataDefinition::data_uuid, std::move(object));
}

}
