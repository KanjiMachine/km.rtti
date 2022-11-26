//!
//! @file   KM/RTTI/Extenders/TypeInfoExtender.h
//! @author KanjiMachine
//! @brief  TypeInfo extension mechanism.
//!

#pragma once

#include "InfoExtender.h"
#include "../Info/Operations.h"
#include "../Info/SafeInfoPointer.h"

// KM.Common
#include <KM/Span.h>

// C++
#include <memory>

namespace km::rtti
{
class Type;
}

namespace km::rtti::info
{
class FunctionInfo;
class TypeInfo;
class VariableInfo;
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
  explicit TypeInfoExtender(info::TypeInfo* t_pInfo);
  ~TypeInfoExtender();

  //! @brief Specify the function that provides enumerators properties for this enum type.
  bool SetEnumeratorsProperties(operations::EnumeratorsProperties t_fnEnumeratorsProperties);

  //! @brief Set the base classes for this class type.
  bool SetBaseClasses(Span<info::BaseClassInfo const> t_baseClasses);

  //! @brief Add a member variable for this type.
  VariableInfoExtender AddVariable(info::VariableInfoPointer t_pMemberVariableInfo);

  //! @brief Add a member function for this type.
  FunctionInfoExtender AddFunction(info::FunctionInfoPointer t_pMemberFunctionInfo);

private:
  info::TypeInfo* GetTypeInfo() const;
};
}
