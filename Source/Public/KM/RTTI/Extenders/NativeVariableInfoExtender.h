//!
//! @file   KM/RTTI/Extenders/NativeVariableInfoExtender.h
//! @author KanjiMachine
//! @brief  Extender for native non-member C++ variables.
//!

#pragma once

#include "VariableInfoExtender.h"

// KM.Common
#include <KM/Traits.h>

namespace km::rtti::extenders
{
//! @brief Extender for native non-member C++ variables.
template<auto PVariable>
class NativeVariableInfoExtender : protected VariableInfoExtender
{
  static_assert(traits::kIsVariablePointerType<std::remove_reference_t<decltype(PVariable)>>, "PVariable must be a pointer to non-member variable.");

public:
  //! @brief Create an owning native variable extender.
  explicit NativeVariableInfoExtender();
  NativeVariableInfoExtender(NativeVariableInfoExtender const&) = delete;
  NativeVariableInfoExtender(NativeVariableInfoExtender&&) = delete;
  ~NativeVariableInfoExtender();

  using VariableInfoExtender::AddData;
  using VariableInfoExtender::AddCustomData;

  //! @brief Refresh the pointer to the variable info object.
  //! This method is called automatically before the native extender function gets executed, to ensure that it points to the correct info object.
  void Refresh();

  NativeVariableInfoExtender& operator=(NativeVariableInfoExtender const&) = delete;
  NativeVariableInfoExtender& operator=(NativeVariableInfoExtender&&) = delete;

private:
  static info::VariableInfo* GetNativeInfo();
};
}

#include "NativeVariableInfoExtender.inl"
