//!
//! @file   KM/RTTI/Extenders/NativeVariableInfoExtender.h
//! @author KanjiMachine
//! @brief  VariableInfo extension mechanism for native C++ non-member variables.
//!

#pragma once

#include "VariableInfoExtender.h"

// KM.Common
#include <KM/Traits.h>

namespace km::rtti::extenders
{
template<auto PVariable>
class NativeVariableInfoExtender : protected VariableInfoExtender
{
  static_assert(traits::kIsVariablePointerType<std::remove_reference_t<decltype(PVariable)>>, "PVariable must be a pointer to non-member variable.");

public:
  explicit NativeVariableInfoExtender();
  NativeVariableInfoExtender(NativeVariableInfoExtender const&) = delete;
  NativeVariableInfoExtender(NativeVariableInfoExtender&&) = delete;
  ~NativeVariableInfoExtender();

  using VariableInfoExtender::AddData;
  using VariableInfoExtender::AddCustomData;

  void Refresh();

  NativeVariableInfoExtender& operator=(NativeVariableInfoExtender const&) = delete;
  NativeVariableInfoExtender& operator=(NativeVariableInfoExtender&&) = delete;

private:
  static info::VariableInfo* GetNativeInfo();
};
}

#include "NativeVariableInfoExtender.inl"
