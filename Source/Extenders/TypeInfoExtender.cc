//!
//! @file   TypeInfoExtender.cc
//! @author KanjiMachine
//! @brief  TypeInfo extension mechanism.
//!

#include "TypeInfoExtender.h"

#include "FunctionInfoExtender.h"
#include "VariableInfoExtender.h"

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

bool TypeInfoExtender::AddBaseClasses(std::span<info::BaseClassInfo const> t_baseClasses)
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

VariableInfoExtender TypeInfoExtender::AddVariable(info::InfoPointer<info::VariableInfo> t_pMemberVariableInfo)
{
  // Only classes can have member variables.
  info::TypeInfo* const pInfo = GetTypeInfo();
  if ((pInfo == nullptr) || (pInfo->category != info::TypeInfo::ECategory::Class) || !t_pMemberVariableInfo)
  {
    return VariableInfoExtender(nullptr);
  }

  // Check that there's no variable with the same name already registered.
  auto const it = std::find_if(
    pInfo->classSpecific.variables.cbegin(),
    pInfo->classSpecific.variables.cend(),
    [name = t_pMemberVariableInfo->name](info::InfoPointer<info::VariableInfo> const& t_pInfo) { return t_pInfo->name == name; }
  );
  if (it != pInfo->classSpecific.variables.cend())
  {
    return VariableInfoExtender(nullptr);
  }

  pInfo->classSpecific.variables.emplace_back(std::move(t_pMemberVariableInfo));
  return VariableInfoExtender(pInfo->classSpecific.variables.back().Get());
}

FunctionInfoExtender TypeInfoExtender::AddFunction(info::InfoPointer<info::FunctionInfo> t_pMemberFunctionInfo)
{
  // Only classes can have member variables.
  info::TypeInfo* const pInfo = GetTypeInfo();
  if ((pInfo == nullptr) || (pInfo->category != info::TypeInfo::ECategory::Class) || !t_pMemberFunctionInfo)
  {
    return FunctionInfoExtender(nullptr);
  }

  // Check that there's no function with the same name already registered.
  // @todo We might support multiple functions with the same name if they have different signatures (ignoring the return type, like in C++).
  auto const it = std::find_if(
    pInfo->classSpecific.functions.cbegin(),
    pInfo->classSpecific.functions.cend(),
    [name = t_pMemberFunctionInfo->name](info::InfoPointer<info::FunctionInfo> const& t_pInfo) { return t_pInfo->name == name; }
  );
  if (it != pInfo->classSpecific.functions.cend())
  {
    return FunctionInfoExtender(nullptr);
  }

  pInfo->classSpecific.functions.emplace_back(std::move(t_pMemberFunctionInfo));
  return FunctionInfoExtender(pInfo->classSpecific.functions.back().Get());
}

info::TypeInfo* TypeInfoExtender::GetTypeInfo() const
{
  return static_cast<info::TypeInfo*>(m_pInfo);
}
}
