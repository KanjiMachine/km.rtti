//!
//! @file   km/rtti/extensions/cpp_variable_info_extender.h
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
class cpp_variable_info_extender : protected variable_info_extender
{
	static_assert(traits::is_object_pointer_v<std::remove_reference_t<decltype(V)>>, "Variable must be a pointer to non-member variable.");

public:
	//! @brief Create a native variable info extender.
	//! @param t_token The token that the extender will use.
	explicit cpp_variable_info_extender(token const& t_token);

	cpp_variable_info_extender(cpp_variable_info_extender const&) = default;
	cpp_variable_info_extender(cpp_variable_info_extender&&) noexcept;

	using variable_info_extender::is_valid;
	using variable_info_extender::add_data;
	using variable_info_extender::add_custom_data;
	using variable_info_extender::operator bool;

	cpp_variable_info_extender& operator=(cpp_variable_info_extender const&) = default;
	cpp_variable_info_extender& operator=(cpp_variable_info_extender&&) noexcept;
};

}

#include "cpp_variable_info_extender.inl"
