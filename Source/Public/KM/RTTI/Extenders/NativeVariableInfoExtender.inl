//!
//! @file   KM/RTTI/Extenders/NativeVariableInfoExtender.inl
//! @author KanjiMachine
//! @brief  VariableInfo extension mechanism for native C++ non-member variables.
//!

#pragma once

#include "NativeVariableInfoExtender.h"

#include "../System.h"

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
