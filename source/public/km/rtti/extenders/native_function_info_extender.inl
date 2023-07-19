//!
//! @file   km/rtti/extenders/native_function_info_extender.inl
//! @author KanjiMachine
//! @brief  Extender for native non-member C++ functions.
//!

#pragma once

#include "native_function_info_extender.h"

#include "../system.h"

namespace km::rtti::extenders
{

template<auto Function>
native_function_info_extender<Function>::native_function_info_extender() :
	function_info_extender{ get_native_info() }
{
}

template<auto Function>
native_function_info_extender<Function>::~native_function_info_extender()
{
}

template<auto Function>
void native_function_info_extender<Function>::refresh()
{
	refresh_info(get_native_info());
	reset_formal_argument_counter();
}

template<auto Function>
info::function_info* native_function_info_extender<Function>::get_native_info()
{
	return detail_rtti::_impl::get_function_info<Function>();
}

}
