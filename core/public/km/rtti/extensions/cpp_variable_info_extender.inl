//!
//! @file   km/rtti/extensions/cpp_variable_info_extender.inl
//! @author KanjiMachine
//! @brief  Extender for native non-member C++ variables.
//!

#pragma once

#include "cpp_variable_info_extender.h"

#include "../_cpp/variables.h"

namespace km::rtti::extensions
{

template<auto V>
cpp_variable_info_extender<V>::cpp_variable_info_extender(token const& t_token) :
	variable_info_extender{ t_token, _cpp_var::get_info<V>() }
{
}

template<auto V>
cpp_variable_info_extender<V>::cpp_variable_info_extender(cpp_variable_info_extender&& t_other) noexcept :
	variable_info_extender{ std::move(t_other) }
{
}

template<auto V>
cpp_variable_info_extender<V>& cpp_variable_info_extender<V>::operator=(cpp_variable_info_extender&& t_other) noexcept
{
	variable_info_extender::operator=(std::move(t_other));
	return *this;
}

}
