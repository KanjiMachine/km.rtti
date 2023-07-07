//!
//! @file   km/rtti/extenders/info_extender.inl
//! @author KanjiMachine
//! @brief  Info extension mechanism.
//!

#pragma once

#include "info_extender.h"

#include "../object.h"

// C++
#include <new>

namespace km::rtti::extenders
{
template<typename TDataClass, typename ...TArgs>
bool InfoExtender::AddData(TArgs&& ...t_args)
{
	if (m_pInfo == nullptr)
	{
		return false;
	}

	using DataType = typename TDataClass::DataType;

	// Construct the data object in place.
	Type const dataType = queryType<DataType>();
	Object object;
	if (!object.Create(kUninitializedConstruct, dataType))
	{
		return false;
	}

	void* const pObject = object.Cast(dataType);
	if (pObject == nullptr)
	{
		return false;
	}

	::new (pObject) DataType(std::forward<TArgs>(t_args)...);
	object.SetInitialized();

	return AddDataInternal(TDataClass::kDataUuid, std::move(object), &TDataClass::kHandler);
}
}
