//!
//! @file   KM/RTTI/Extenders/VariableInfoExtender.h
//! @author KanjiMachine
//! @brief  VariableInfo extension mechanism.
//!

#pragma once

#include "InfoExtender.h"

namespace km::rtti::info
{
struct VariableInfo;
}

namespace km::rtti::extenders
{
//! @brief Class that provides a mechanism to extend existing VariableInfo objects with info that cannot be retrieved automatically.
//! This class can be used also to attach custom data to a VariableInfo object.
class KM_RTTI_API VariableInfoExtender : public InfoExtender
{
public:
  explicit VariableInfoExtender(info::VariableInfo* t_pInfo);
  ~VariableInfoExtender();
};
}
