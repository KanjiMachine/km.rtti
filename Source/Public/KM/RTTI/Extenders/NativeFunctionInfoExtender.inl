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
  FunctionInfoExtender(rtti::detail::SystemPrivate::GetFunctionInfo<PFunction>())
{
}
}
