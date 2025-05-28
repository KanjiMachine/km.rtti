//!
//! @file   km/rtti/info/data.h
//! @author KanjiMachine
//! @brief  Data that can be attached to info objects.
//!

#pragma once

// km.common
#include <km/macro_utils.h>

#include "../object.h"

namespace km::rtti
{
class formal_argument;
class function;
class type;
class variable;
}

namespace km::rtti::extenders
{
class info_extender;
}

namespace km::rtti::info
{

//! @brief Data that can be attached to an info object.
struct data
{
	//! @brief The data's value.
	object value;

	//! @brief The extender that owns this data.
	extenders::info_extender const* owner = nullptr;
};

}
