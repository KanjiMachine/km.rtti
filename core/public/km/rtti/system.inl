//!
//! @file   km/rtti/system.inl
//! @author KanjiMachine
//! @brief  RTTI system and global registry API.
//!

#pragma once

#include "system.h"

// km.common
#include <km/traits.h>

#include "_cpp/functions.h"
#include "_cpp/types.h"
#include "_cpp/variables.h"

namespace km::rtti::_cpp
{
template<typename T>
type get_type();
template<auto V>
variable get_variable();
template<auto F>
function get_function();
}

namespace km::rtti::global_registry
{

template<typename T>
type query_type()
{
	return _cpp::get_type<T>();
}

template<typename T>
cvr_type query_cvr_type()
{
	return cvr_type{
		_cpp::get_type<traits::remove_cvref_t<T>>(),
		std::is_const_v<std::remove_reference_t<T>>,
		std::is_volatile_v<std::remove_reference_t<T>>,
		std::is_reference_v<T>,
		std::is_rvalue_reference_v<T>
	};
}

template<auto V, typename>
variable query_variable()
{
	return _cpp::get_variable<V>();
}

template<auto F, typename>
function query_function()
{
	return _cpp::get_function<F>();
}

}
