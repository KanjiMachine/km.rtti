//!
//! @file   km/rtti/extenders/native_function_info_extender.inl
//! @author KanjiMachine
//! @brief  Extender for native non-member C++ functions.
//!

#pragma once

#include "native_function_info_extender.h"

#include "../system.h"

namespace km::rtti::extenders
{
template<auto PFunction>
NativeFunctionInfoExtender<PFunction>::NativeFunctionInfoExtender() :
	FunctionInfoExtender(GetNativeInfo())
{
}

template<auto PFunction>
NativeFunctionInfoExtender<PFunction>::~NativeFunctionInfoExtender()
{
}

template<auto PFunction>
void NativeFunctionInfoExtender<PFunction>::Refresh()
{
	RefreshInfo(GetNativeInfo());
	ResetFormalArgumentCounter();
}

template<auto PFunction>
info::FunctionInfo* NativeFunctionInfoExtender<PFunction>::GetNativeInfo()
{
	return detail_rtti::SystemPrivate::GetFunctionInfo<PFunction>();
}
}
