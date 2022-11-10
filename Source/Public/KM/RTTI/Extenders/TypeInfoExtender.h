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
struct FunctionInfo;
struct TypeInfo;
struct VariableInfo;
}

namespace km::rtti::extenders
{
class FunctionInfoExtender;
class VariableInfoExtender;
}

namespace km::rtti::extenders
{
//! @brief Class that provides a mechanism to extend existing TypeInfo objects with info that cannot be retrieved automatically.
//! This class can be used also to attach custom data to a TypeInfo object.
class KM_RTTI_API TypeInfoExtender : public InfoExtender
{
public:
  explicit TypeInfoExtender(info::TypeInfo* t_pInfo);
  ~TypeInfoExtender();

  //! @brief Specify the function that provides enumerators properties for this enum type.
  bool SetEnumeratorsProperties(operations::GetEnumeratorsProperties t_fnGetEnumeratorsProperties);

  //! @brief Add base classes for this class type.
  bool AddBaseClasses(Span<info::BaseClassInfo const> t_baseClasses);

  //! @brief Add a member variable for this class type.
  VariableInfoExtender AddVariable(info::VariableInfoPointer t_pMemberVariableInfo);

  //! @brief Add a member function for this non-void type.
  FunctionInfoExtender AddFunction(info::FunctionInfoPointer t_pMemberFunctionInfo);

private:
  info::TypeInfo* GetTypeInfo() const;
};
}
