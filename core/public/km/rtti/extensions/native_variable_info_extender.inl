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

template<auto V>
native_variable_info_extender<V>::native_variable_info_extender(token const& t_token) :
	variable_info_extender{ t_token, detail_rtti::_impl::get_variable_info<V>() }
{
}

template<auto V>
native_variable_info_extender<V>::native_variable_info_extender(native_variable_info_extender&& t_other) noexcept :
	variable_info_extender{ std::move(t_other) }
{
}

template<auto V>
native_variable_info_extender<V>& native_variable_info_extender<V>::operator=(native_variable_info_extender&& t_other) noexcept
{
	variable_info_extender::operator=(std::move(t_other));
	return *this;
}

}
