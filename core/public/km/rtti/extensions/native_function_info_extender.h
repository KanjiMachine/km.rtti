//!
//! @file   km/rtti/extensions/native_function_info_extender.h
//! @author KanjiMachine
//! @brief  Extender for native non-member C++ functions.
//!

#pragma once

// km.common
#include <km/traits.h>

#include "function_info_extender.h"

namespace km::rtti::extensions
{

//! @brief Extender for native non-member C++ functions.
template<auto F>
class native_function_info_extender : protected function_info_extender
{
	static_assert(traits::is_function_pointer_v<std::remove_reference_t<decltype(F)>>, "Function must be a pointer to non-member function.");

public:
	//! @brief Create a native function info extender.
	//! @param t_token The token associated to the extensions added by this extender.
	explicit native_function_info_extender(token const* t_token);
	native_function_info_extender(native_function_info_extender const&) = default;
	native_function_info_extender(native_function_info_extender&&) noexcept;

	using function_info_extender::get_next_formal_argument;
	using function_info_extender::is_valid;
	using function_info_extender::add_data;
	using function_info_extender::add_custom_data;
	using function_info_extender::operator bool;

	native_function_info_extender& operator=(native_function_info_extender const&) = default;
	native_function_info_extender& operator=(native_function_info_extender&&) noexcept;
};

}

#include "native_function_info_extender.inl"
