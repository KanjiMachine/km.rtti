//!
//! @file   km/rtti/extensions/native_function_info_extender.inl
//! @author KanjiMachine
//! @brief  Extender for native non-member C++ functions.
//!

#pragma once

#include "native_function_info_extender.h"

#include "../system.h"

namespace km::rtti::extenders
{

template<auto Function>
native_function_info_extender<Function>::native_function_info_extender(extenders::token const* t_token) :
	function_info_extender{ t_token, detail_rtti::_impl::get_function_info<Function>() }
{
}

}
