//!
//! @file   km/rtti/extenders/formal_argument_info_extender.inl
//! @author KanjiMachine
//! @brief  Extender for formal arguments.
//!

#pragma once

#include "formal_argument_info_extender.h"

#include "../object.h"
#include "../system.h"

// C++
#include <new>

namespace km::rtti::extenders
{
template<typename TDefaultValue, typename ...TArgs>
bool FormalArgumentInfoExtender::SetDefaultValue(std::in_place_type_t<TDefaultValue>, TArgs&& ...t_args)
{
	Type const defaultValueType = queryType<TDefaultValue>();

	// Construct the default value in place.
	// We don't use a reflected constructor, because the one we need might not be reflected.
	Object defaultValue;
	if (!defaultValue.Create(kUninitializedConstruct, defaultValueType))
	{
		return false;
	}

	void* const pDefaultValue = defaultValue.Cast(defaultValueType);
	if (pDefaultValue == nullptr)
	{
		return false;
	}

	::new (pDefaultValue) TDefaultValue(std::forward<TArgs>(t_args)...);
	defaultValue.SetInitialized();

	return SetDefaultValue(std::move(defaultValue));
}
}
