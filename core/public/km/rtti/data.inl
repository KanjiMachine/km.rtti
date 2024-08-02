//!
//! \file   km/rtti/data.inl
//! \author KanjiMachine
//! \brief  Custom data definitions and utility functions to query attached data from identifiers.
//!

#pragma once

#include "data.h"

#include "object.h"

namespace km::rtti
{

template<typename DataDefinition, typename Identifier, std::enable_if_t<traits::is_data_definition_v<DataDefinition>>*>
typename DataDefinition::data_type const* query_data(Identifier t_identifier)
{
	using data_type = typename DataDefinition::data_type;
	return static_cast<data_type const*>(t_identifier.get_data(DataDefinition::data_uuid).template upcast<data_type const&>().get_raw_const_pointer());
}

}
