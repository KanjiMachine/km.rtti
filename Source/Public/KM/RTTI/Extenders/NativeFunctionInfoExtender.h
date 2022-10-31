//!
//! @file   KM/RTTI/Extenders/NativeFunctionInfoExtender.h
//! @author KanjiMachine
//! @brief  FunctionInfo extension mechanism for native C++ non-member functions.
//!

#pragma once

#include "FunctionInfoExtender.h"

// KM.Common
#include <KM/Traits.h>

namespace km::rtti::extenders
{
template<auto PFunction>
class NativeFunctionInfoExtender : protected FunctionInfoExtender
{
  static_assert(traits::kIsFunctionPointerType<std::remove_reference_t<decltype(PFunction)>>, "PFunction must be a pointer to non-member function.");

public:
  explicit NativeFunctionInfoExtender();

  using FunctionInfoExtender::GetNextFormalArgument;
  using FunctionInfoExtender::AddData;
  using FunctionInfoExtender::AddCustomData;
};
}

#include "NativeFunctionInfoExtender.inl"
