//!
//! \file   km/rtti/serialization/data.inl
//! \author KanjiMachine
//! \brief  Data definitions used by RTTI serialization.
//!

#pragma once

#include "data.h"

// km.common
#include <km/format_string.h>

// km.rtti
#include <km/rtti/system.h>

// km.serialization
#include <km/serialization/archive.h>
#include <km/serialization/error.h>

namespace km::rtti::serialization
{

template<typename T>
proxy::proxy(extensions::implicit_type_argument_tag<T>) noexcept :
	proxy{ &_proxy_impl<T> }
{
}

//! \brief Proxy serialization function implementation for C++ types.
//! \tparam T The type.
//! \param t_archive The serialization archive.
//! \param t_value Pointer to the value of type 't_type' to serialize.
//! \param t_type The type of the value to serialize.
template<typename T>
void proxy::_proxy_impl(archive& t_archive, void* t_value, type t_type)
{
	if (t_type == query_type<T>())
	{
		t_archive(*static_cast<T*>(t_value));
	}
	else
	{
		const_string_view const expected_type_name = query_type<T>().get_name();
		const_string_view const object_type_name = t_type.get_name();
		throw runtime_error{
			t_archive,
			"Failed to serialize value of RTTI object; this proxy expects the value's type to be '" KM_FMT_STRING_VIEW "', but it's actually '" KM_FMT_STRING_VIEW "'.",
			KM_FMTARG_STRING_VIEW(expected_type_name),
			KM_FMTARG_STRING_VIEW(object_type_name)
		};
	}
}

template<typename T, std::enable_if_t<std::is_enum_v<T>>*>
use_enum_rtti_data::use_enum_rtti_data(extensions::implicit_type_argument_tag<T>) :
	use_enum_rtti_data{ type_id::of<T>(), query_type<T>() }
{
}

}
