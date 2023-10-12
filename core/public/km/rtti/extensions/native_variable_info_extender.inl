//!
//! @file   km/rtti/extensions/native_variable_info_extender.inl
//! @author KanjiMachine
//! @brief  Extender for native non-member C++ variables.
//!

#pragma once

#include "native_variable_info_extender.h"

#include "../system.h"

namespace km::rtti::extensions
{

template<auto Variable>
native_variable_info_extender<Variable>::native_variable_info_extender(token const* t_token) :
	variable_info_extender{ t_token, detail_rtti::_impl::get_variable_info<Variable>() }
{
}

}
