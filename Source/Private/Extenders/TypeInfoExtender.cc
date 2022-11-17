//!
//! @file   Extenders/TypeInfoExtender.cc
//! @author KanjiMachine
//! @brief  TypeInfo extension mechanism.
//!

#include "Extenders/TypeInfoExtender.h"

#include "Extenders/FunctionInfoExtender.h"
#include "Extenders/VariableInfoExtender.h"

#include "Info/FunctionInfo.h"
#include "Info/TypeInfo.h"
#include "Info/VariableInfo.h"

namespace km::rtti::extenders
{
TypeInfoExtender::TypeInfoExtender(info::TypeInfo* t_pInfo) :
  InfoExtender(t_pInfo)
{
}

TypeInfoExtender::~TypeInfoExtender()
{
}

bool TypeInfoExtender::SetEnumeratorsProperties(operations::GetEnumeratorsProperties t_fnGetEnumeratorsProperties)
{
  info::TypeInfo* const pInfo = GetTypeInfo();
  if ((pInfo == nullptr) || (pInfo->category != info::TypeInfo::ECategory::Enum) || (t_fnGetEnumeratorsProperties == nullptr))
  {
    return false;
  }

  pInfo->enumSpecific.fnGetEnumeratorsProperties = t_fnGetEnumeratorsProperties;
  return true;
}

bool TypeInfoExtender::AddBaseClasses(Span<info::BaseClassInfo const> t_baseClasses)
{
  // Only classes can have base types.
  info::TypeInfo* const pInfo = GetTypeInfo();
  if ((pInfo == nullptr) || (pInfo->category != info::TypeInfo::ECategory::Class) || t_baseClasses.empty())
  {
    return false;
  }

  // Check that all the base types are classes as well.
  for (auto const [baseClass, fnTypeCast] : t_baseClasses)
  {
    if (!baseClass.IsClass() || (fnTypeCast == nullptr))
    {
      return false;
    }
  }

  pInfo->classSpecific.baseClasses.reserve(pInfo->classSpecific.baseClasses.size() + t_baseClasses.size());
  for (info::BaseClassInfo const& baseClassInfo : t_baseClasses)
  {
    pInfo->classSpecific.baseClasses.emplace_back(baseClassInfo);
  }
  return true;
}

VariableInfoExtender TypeInfoExtender::AddVariable(info::VariableInfoPointer t_pMemberVariableInfo)
{
  // Only classes can have member variables.
  info::TypeInfo* const pInfo = GetTypeInfo();
  if ((pInfo == nullptr) || (pInfo->category != info::TypeInfo::ECategory::Class) || !t_pMemberVariableInfo)
  {
    return VariableInfoExtender(nullptr);
  }

  pInfo->classSpecific.variables.emplace_back(std::move(t_pMemberVariableInfo));
  return VariableInfoExtender(pInfo->classSpecific.variables.back().Get());
}

FunctionInfoExtender TypeInfoExtender::AddFunction(info::FunctionInfoPointer t_pMemberFunctionInfo)
{
  // Only non-void types can have member functions.
  info::TypeInfo* const pInfo = GetTypeInfo();
  if ((pInfo == nullptr) || (pInfo->category == info::TypeInfo::ECategory::Void) || !t_pMemberFunctionInfo)
  {
    return FunctionInfoExtender(nullptr);
  }

  pInfo->functions.emplace_back(std::move(t_pMemberFunctionInfo));
  return FunctionInfoExtender(pInfo->functions.back().Get());
}

info::TypeInfo* TypeInfoExtender::GetTypeInfo() const
{
  return static_cast<info::TypeInfo*>(m_pInfo);
}
}
