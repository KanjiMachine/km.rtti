//!
//! @file   km/rtti/extensions/native_variable_info_extender.h
//! @author KanjiMachine
//! @brief  Extender for native non-member C++ variables.
//!

#pragma once

// km.common
#include <km/traits.h>

#include "variable_info_extender.h"

namespace km::rtti::extensions
{

//! @brief Extender for native non-member C++ variables.
template<auto V>
class native_variable_info_extender : protected variable_info_extender
{
	static_assert(traits::is_object_pointer_v<std::remove_reference_t<decltype(V)>>, "Variable must be a pointer to non-member variable.");

public:
	//! @brief Create a native variable info extender.
	//! @param t_token The token associated to the extensions added by this extender.
	explicit native_variable_info_extender(token const* t_token);
	native_variable_info_extender(native_variable_info_extender const&) = default;
	native_variable_info_extender(native_variable_info_extender&&) noexcept;

	using variable_info_extender::is_valid;
	using variable_info_extender::add_data;
	using variable_info_extender::add_custom_data;
	using variable_info_extender::operator bool;

	native_variable_info_extender& operator=(native_variable_info_extender const&) = default;
	native_variable_info_extender& operator=(native_variable_info_extender&&) noexcept;
};

}

#include "native_variable_info_extender.inl"
