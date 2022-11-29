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
  NativeFunctionInfoExtender(NativeFunctionInfoExtender const&) = delete;
  NativeFunctionInfoExtender(NativeFunctionInfoExtender&&) = delete;
  ~NativeFunctionInfoExtender();

  using FunctionInfoExtender::GetNextFormalArgument;
  using FunctionInfoExtender::AddData;
  using FunctionInfoExtender::AddCustomData;

  void Refresh();

  NativeFunctionInfoExtender& operator=(NativeFunctionInfoExtender const&) = delete;
  NativeFunctionInfoExtender& operator=(NativeFunctionInfoExtender&&) = delete;

private:
  static info::FunctionInfo* GetNativeInfo();
};
}

#include "NativeFunctionInfoExtender.inl"
