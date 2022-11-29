//!
//! @file   KM/RTTI/Extenders/NativeFunctionInfoExtender.inl
//! @author KanjiMachine
//! @brief  FunctionInfo extension mechanism for native C++ non-member functions.
//!

#pragma once

#include "NativeFunctionInfoExtender.h"

#include "../System.h"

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
