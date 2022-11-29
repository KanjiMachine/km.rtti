//!
//! @file   KM/RTTI/Extenders/TypeInfoExtender.h
//! @author KanjiMachine
//! @brief  TypeInfo extension mechanism.
//!

#pragma once

#include "InfoExtender.h"
#include "../Info/FunctionInfo.h"
#include "../Info/Operations.h"
#include "../Info/VariableInfo.h"

// KM.Common
#include <KM/Span.h>

namespace km::rtti::info
{
class TypeInfo;
struct BaseClassInfo;
}

namespace km::rtti::extenders
{
class FunctionInfoExtender;
class VariableInfoExtender;
}

namespace km::rtti::extenders
{
//! @brief Class that provides a mechanism to inject custom information into a TypeInfo.
class KM_RTTI_API TypeInfoExtender : public InfoExtender
{
public:
  explicit TypeInfoExtender(info::TypeInfo* t_pInfo, InfoExtender const* t_pOwner = nullptr);

  TypeInfoExtender(TypeInfoExtender const&) = delete;
  TypeInfoExtender(TypeInfoExtender&&) = delete;
  virtual ~TypeInfoExtender();

  //! @brief Specify the function that provides enumerators properties for this enum type.
  bool SetEnumeratorsProperties(operations::EnumeratorsProperties t_fnEnumeratorsProperties);

  //! @brief Set the base classes for this class type.
  bool SetBaseClasses(Span<info::BaseClassInfo const> t_baseClasses);

  //! @brief Add a member variable for this type.
  VariableInfoExtender AddVariable(std::unique_ptr<info::VariableInfo> t_pMemberVariableInfo);

  //! @brief Add a member function for this type.
  FunctionInfoExtender AddFunction(std::unique_ptr<info::FunctionInfo> t_pMemberFunctionInfo);

  TypeInfoExtender& operator=(TypeInfoExtender const&) = delete;
  TypeInfoExtender& operator=(TypeInfoExtender&&) = delete;

protected:
  info::TypeInfo*     GetTypeInfo() const { return static_cast<info::TypeInfo*>(InfoExtender::GetInfo()); }
  info::VariableInfo* AddVariableInfo(std::unique_ptr<info::VariableInfo> t_pMemberVariableInfo);
  info::FunctionInfo* AddFunctionInfo(std::unique_ptr<info::FunctionInfo> t_pMemberFunctionInfo);
};
}
