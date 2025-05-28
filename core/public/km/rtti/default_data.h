//!
//! \file   km/rtti/default_data.h
//! \author KanjiMachine
//! \brief  Collection of predefined and commonly used custom data definitions.
//!

#pragma once

// C++
#include <string>

// km.common
#include <km/macro_utils.h>
#include <km/uuid.h>

#include "data.h"

//! \brief Namespace holding default data definitions provided by km.rtti.
namespace km::rtti::default_data
{

//! \brief Custom data type that provides a user-defined label for the info it's attached to.
struct label : data_definition
{
	KM_NAMESPACE_CLASS(label)
	static constexpr uuid data_uuid = "ba6a8c30-135d-4018-9001-05605eb6f5da"_uuid;
	using data_type = std::string;
};
static_assert(is_data_definition_v<label>);

//! \brief Custom data type that provides a description for the info it's attached to.
struct description : data_definition
{
	KM_NAMESPACE_CLASS(description)
	static constexpr uuid data_uuid = "4cbe3efb-d788-4b8d-9bda-f38e57c420c5"_uuid;
	using data_type = std::string;
};
static_assert(is_data_definition_v<description>);

}
