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

template<typename DataDefinition, typename ...Arguments, std::enable_if_t<
	is_data_definition_constructible_with_arguments_v<DataDefinition, Arguments...>
>*>
bool info_extender::add_data(Arguments&& ...t_arguments)
{
	using data_type = typename DataDefinition::data_type;

	if (m_info == nullptr)
	{
		return false;
	}
	return add_custom_data(
		DataDefinition::data_uuid,
		object::make<data_type>(native_initialization, std::forward<Arguments>(t_arguments)...)
	);
}

}
