//!
//! @file   km/rtti/extensions/native_function_info_extender.inl
//! @author KanjiMachine
//! @brief  Extender for native non-member C++ functions.
//!

#pragma once

#include "native_function_info_extender.h"

#include "../system.h"

namespace km::rtti::extensions
{

template<auto F>
native_function_info_extender<F>::native_function_info_extender(token const& t_token) :
	function_info_extender{ t_token, detail_rtti::_impl::get_function_info<F>() }
{
}

template<auto F>
native_function_info_extender<F>::native_function_info_extender(native_function_info_extender&& t_other) noexcept :
	function_info_extender{ std::move(t_other) }
{
}

template<auto F>
native_function_info_extender<F>& native_function_info_extender<F>::operator=(native_function_info_extender&& t_other) noexcept
{
	function_info_extender::operator=(std::move(t_other));
	return *this;
}

}
