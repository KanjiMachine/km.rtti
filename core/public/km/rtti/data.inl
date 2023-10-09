//!
//! @file   km/rtti/data.inl
//! @author KanjiMachine
//! @brief  Custom data definitions and utility functions to query attached data from identifiers.
//!

#pragma once

#include "data.h"

#include "object.h"

namespace km::rtti
{

template<typename DataDefinition, typename Identifier, typename>
typename DataDefinition::data_type const* query_data(Identifier t_identifier)
{
	using data_type = typename DataDefinition::data_type;
	return t_identifier.get_data(DataDefinition::data_uuid).template cast<data_type const>();
}

}
