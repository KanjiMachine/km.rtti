//!
//! @file   km/rtti/extensions/cpp_function_info_extender.inl
//! @author KanjiMachine
//! @brief  Extender for native non-member C++ functions.
//!

#pragma once

#include "cpp_function_info_extender.h"

#include "../_cpp/functions.h"

namespace km::rtti::extensions
{

template<auto F>
cpp_function_info_extender<F>::cpp_function_info_extender(token const& t_token) :
	function_info_extender{ t_token, _cpp_fun::get_info<F>() }
{
}

template<auto F>
cpp_function_info_extender<F>::cpp_function_info_extender(cpp_function_info_extender&& t_other) noexcept :
	function_info_extender{ std::move(t_other) }
{
}

template<auto F>
cpp_function_info_extender<F>& cpp_function_info_extender<F>::operator=(cpp_function_info_extender&& t_other) noexcept
{
	function_info_extender::operator=(std::move(t_other));
	return *this;
}

}
