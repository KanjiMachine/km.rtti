//!
//! @file   km/rtti/extensions/cpp_function_info_extender.h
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
class cpp_function_info_extender : protected function_info_extender
{
	static_assert(traits::is_function_pointer_v<std::remove_reference_t<decltype(F)>>, "Function must be a pointer to non-member function.");

public:
	//! @brief Create a native function info extender.
	//! @param t_token The token that the extender will use.
	explicit cpp_function_info_extender(token const& t_token);

	cpp_function_info_extender(cpp_function_info_extender const&) = default;
	cpp_function_info_extender(cpp_function_info_extender&&) noexcept;

	using function_info_extender::get_next_formal_argument;
	using function_info_extender::is_valid;
	using function_info_extender::add_data;
	using function_info_extender::add_custom_data;
	using function_info_extender::operator bool;

	cpp_function_info_extender& operator=(cpp_function_info_extender const&) = default;
	cpp_function_info_extender& operator=(cpp_function_info_extender&&) noexcept;
};

}

#include "cpp_function_info_extender.inl"
