//!
//! @file   Extenders/NativeVariableInfoExtender.inl
//! @author KanjiMachine
//! @brief  VariableInfo extension mechanism for native global C++ variables.
//!

#pragma once

#include "NativeVariableInfoExtender.h"

#include "../System.h"

namespace km::rtti::extenders
{
template<auto PVariable>
NativeVariableInfoExtender<PVariable>::NativeVariableInfoExtender() :
  VariableInfoExtender(rtti::detail::SystemPrivate::GetVariableInfo<PVariable>())
{
}
}
