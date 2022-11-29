//!
//! @file   KM/RTTI/Extenders/NativeFunctionInfoExtender.h
//! @author KanjiMachine
//! @brief  Extender for native non-member C++ functions.
//!

#pragma once

#include "FunctionInfoExtender.h"

// KM.Common
#include <KM/Traits.h>

namespace km::rtti::extenders
{
//! @brief Extender for native non-member C++ functions.
template<auto PFunction>
class NativeFunctionInfoExtender : protected FunctionInfoExtender
{
  static_assert(traits::kIsFunctionPointerType<std::remove_reference_t<decltype(PFunction)>>, "PFunction must be a pointer to non-member function.");

public:
  //! @brief Create an owning native function extender.
  explicit NativeFunctionInfoExtender();
  NativeFunctionInfoExtender(NativeFunctionInfoExtender const&) = delete;
  NativeFunctionInfoExtender(NativeFunctionInfoExtender&&) = delete;
  ~NativeFunctionInfoExtender();

  using FunctionInfoExtender::GetNextFormalArgument;
  using FunctionInfoExtender::AddData;
  using FunctionInfoExtender::AddCustomData;

  //! @brief Refresh the pointer to the function info object.
  //! It also resets the formal argument counter used by GetNextFormalArgument().
  //! This method is called automatically before the native extender function gets executed, to ensure that it points to the correct info object.
  void Refresh();

  NativeFunctionInfoExtender& operator=(NativeFunctionInfoExtender const&) = delete;
  NativeFunctionInfoExtender& operator=(NativeFunctionInfoExtender&&) = delete;

private:
  static info::FunctionInfo* GetNativeInfo();
};
}

#include "NativeFunctionInfoExtender.inl"
