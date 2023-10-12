//!
//! @file   km/rtti/extensions/info_extender.inl
//! @author KanjiMachine
//! @brief  Info extension mechanism.
//!

#pragma once

#include "info_extender.h"

// C++
#include <new>

#include "../object.h"

namespace km::rtti::extensions
{

template<typename DataDefinition, typename ...Args, typename>
bool info_extender::add_data(Args&& ...t_args)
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

	void* const data_object = object.cast(data_object_type);
	if (data_object == nullptr)
	{
		return false;
	}

	::new (data_object) data_type(std::forward<Args>(t_args)...);
	object.set_initialized();

	return add_custom_data(DataDefinition::data_uuid, std::move(object));
}

}
