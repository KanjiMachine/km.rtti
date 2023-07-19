//!
//! @file   km/rtti/extenders/native_function_info_extender.h
//! @author KanjiMachine
//! @brief  Extender for native non-member C++ functions.
//!

#pragma once

// km.common
#include <km/traits.h>

#include "function_info_extender.h"

namespace km::rtti::extenders
{

//! @brief Extender for native non-member C++ functions.
template<auto Function>
class native_function_info_extender : protected function_info_extender
{
	static_assert(traits::is_function_pointer_v<std::remove_reference_t<decltype(Function)>>, "Function must be a pointer to non-member function.");

public:
	//! @brief Create an owning native function extender.
	explicit native_function_info_extender();
	native_function_info_extender(native_function_info_extender const&) = delete;
	native_function_info_extender(native_function_info_extender&&) = delete;
	~native_function_info_extender();

	using function_info_extender::get_next_formal_argument;
	using function_info_extender::add_data;
	using function_info_extender::add_custom_data;

	//! @brief Refresh the pointer to the function info object.
	//! It also resets the formal argument counter used by get_next_formal_argument().
	//! This method is called automatically before the native extender function gets executed, to ensure that it points to the correct info object.
	void refresh();

	native_function_info_extender& operator=(native_function_info_extender const&) = delete;
	native_function_info_extender& operator=(native_function_info_extender&&) = delete;

private:
	static info::function_info* get_native_info();
};

}

#include "native_function_info_extender.inl"
