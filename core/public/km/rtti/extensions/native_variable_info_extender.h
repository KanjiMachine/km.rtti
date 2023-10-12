//!
//! @file   km/rtti/extensions/native_variable_info_extender.h
//! @author KanjiMachine
//! @brief  Extender for native non-member C++ variables.
//!

#pragma once

// km.common
#include <km/traits.h>

#include "variable_info_extender.h"

namespace km::rtti::extenders
{

//! @brief Extender for native non-member C++ variables.
template<auto Variable>
class native_variable_info_extender : protected variable_info_extender
{
	static_assert(traits::is_object_pointer_v<std::remove_reference_t<decltype(Variable)>>, "Variable must be a pointer to non-member variable.");

public:
	//! @brief Create a native variable info extender.
	//! @param t_token The token associated to the extensions added by this extender.
	explicit native_variable_info_extender(extenders::token const* t_token);

	using variable_info_extender::add_data;
	using variable_info_extender::add_custom_data;
};

}

#include "native_variable_info_extender.inl"
