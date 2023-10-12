//!
//! @file   km/rtti/extensions/formal_argument_info_extender.inl
//! @author KanjiMachine
//! @brief  Extender for formal arguments.
//!

#pragma once

#include "formal_argument_info_extender.h"

// C++
#include <new>

#include "../object.h"
#include "../system.h"

namespace km::rtti::extensions
{

template<typename T, typename ...Args>
bool formal_argument_info_extender::set_default_value(std::in_place_type_t<T>, Args&& ...t_args)
{
	type const default_value_type = query_type<T>();

	// Construct the default value in place.
	object default_value;
	if (!default_value.create(no_initialization, default_value_type))
	{
		return false;
	}

	void* const value = default_value.cast(default_value_type);
	if (value == nullptr)
	{
		return false;
	}

	::new (value) T(std::forward<Args>(t_args)...);
	default_value.set_initialized();

	return set_default_value(std::move(default_value));
}

}
