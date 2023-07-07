//!
//! @file   km/rtti/extenders/native_variable_info_extender.inl
//! @author KanjiMachine
//! @brief  Extender for native non-member C++ variables.
//!

#pragma once

#include "native_variable_info_extender.h"

#include "../system.h"

namespace km::rtti::extenders
{
template<auto PVariable>
NativeVariableInfoExtender<PVariable>::NativeVariableInfoExtender() :
	VariableInfoExtender(GetNativeInfo())
{
}

template<auto PVariable>
NativeVariableInfoExtender<PVariable>::~NativeVariableInfoExtender()
{
}

template<auto PVariable>
void NativeVariableInfoExtender<PVariable>::Refresh()
{
	RefreshInfo(GetNativeInfo());
}

template<auto PVariable>
info::VariableInfo* NativeVariableInfoExtender<PVariable>::GetNativeInfo()
{
	return detail_rtti::SystemPrivate::GetVariableInfo<PVariable>();
}
}
