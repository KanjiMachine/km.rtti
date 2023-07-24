//!
//! @file   km/rtti/extenders/native_variable_info_extender.h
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
	//! @brief Create an owning native variable extender.
	explicit native_variable_info_extender();
	native_variable_info_extender(native_variable_info_extender const&) = delete;
	native_variable_info_extender(native_variable_info_extender&&) = delete;
	~native_variable_info_extender();

	using variable_info_extender::add_data;
	using variable_info_extender::add_custom_data;

	//! @brief Refresh the pointer to the variable info object.
	//! This method is called automatically before the native extender function gets executed, to ensure that it points to the correct info object.
	void refresh();

	native_variable_info_extender& operator=(native_variable_info_extender const&) = delete;
	native_variable_info_extender& operator=(native_variable_info_extender&&) = delete;

private:
	static info::variable_info* get_native_info();
};

}

#include "native_variable_info_extender.inl"
