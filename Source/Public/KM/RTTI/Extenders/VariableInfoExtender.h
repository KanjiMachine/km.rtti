//!
//! @file   KM/RTTI/Extenders/VariableInfoExtender.h
//! @author KanjiMachine
//! @brief  Extender for variables.
//!

#pragma once

#include "InfoExtender.h"

namespace km::rtti::info
{
class VariableInfo;
}

namespace km::rtti::extenders
{
  //! @brief Extender for variables.
  class KM_RTTI_API VariableInfoExtender : public InfoExtender
{
public:
  //! @brief Create a variable extender.
  //! @param t_pInfo The variable info object to extend.
  //! @param t_pOwner The extender that will own the changes introduced by this extender; if nullptr, then this extender will own the changes.
  explicit VariableInfoExtender(info::VariableInfo* t_pInfo, InfoExtender const* t_pOwner = nullptr);

  VariableInfoExtender(VariableInfoExtender const&) = delete;
  VariableInfoExtender(VariableInfoExtender&&) = delete;
  virtual ~VariableInfoExtender();

  VariableInfoExtender& operator=(VariableInfoExtender const&) = delete;
  VariableInfoExtender& operator=(VariableInfoExtender&&) = delete;

protected:
  info::VariableInfo* GetInfo() const { return static_cast<info::VariableInfo*>(InfoExtender::GetInfo()); }
};
}
