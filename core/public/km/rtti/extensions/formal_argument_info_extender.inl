//!
//! \file   km/rtti/extensions/formal_argument_info_extender.inl
//! \author KanjiMachine
//! \brief  Extender for formal arguments.
//!

#pragma once

#include "formal_argument_info_extender.h"

// C++
#include <new>

#include "../object.h"
#include "../system.h"

namespace km::rtti::extensions
{

template<typename T, typename ...Args>
bool formal_argument_info_extender::set_default_value(std::in_place_type_t<T>, Args&& ...t_args)
{
	return set_default_value(object::make<T>(native_initialization, std::forward<Args>(t_args)...));
}

}
