//!
//! @file   km/rtti/extenders/native_variable_info_extender.inl
//! @author KanjiMachine
//! @brief  Extender for native non-member C++ variables.
//!

#pragma once

#include "native_variable_info_extender.h"

#include "../system.h"

namespace km::rtti::extenders
{

template<auto Variable>
native_variable_info_extender<Variable>::native_variable_info_extender() :
	variable_info_extender{ get_native_info() }
{
}

template<auto Variable>
native_variable_info_extender<Variable>::~native_variable_info_extender()
{
}

template<auto Variable>
void native_variable_info_extender<Variable>::refresh()
{
	refresh_info(get_native_info());
}

template<auto Variable>
info::variable_info* native_variable_info_extender<Variable>::get_native_info()
{
	return detail_rtti::_impl::get_variable_info<Variable>();
}

}
