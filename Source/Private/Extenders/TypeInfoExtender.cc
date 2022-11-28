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

bool TypeInfoExtender::SetEnumeratorsProperties(operations::EnumeratorsProperties t_fnEnumeratorsProperties)
{
  info::TypeInfo* const pInfo = GetTypeInfo();
  if (pInfo == nullptr)
  {
    return false;
  }

  return pInfo->SetEnumeratorPropertiesFunction(t_fnEnumeratorsProperties);
}

bool TypeInfoExtender::SetBaseClasses(Span<info::BaseClassInfo const> t_baseClasses)
{
  info::TypeInfo* const pInfo = GetTypeInfo();
  if (pInfo == nullptr)
  {
    return false;
  }

  return pInfo->SetBaseClasses(t_baseClasses);
}

VariableInfoExtender TypeInfoExtender::AddVariable(std::unique_ptr<info::VariableInfo> t_pMemberVariableInfo)
{
  info::TypeInfo* const pInfo = GetTypeInfo();
  if (pInfo == nullptr)
  {
    return VariableInfoExtender{ nullptr };
  }

  if (!pInfo->AddVariables({ &t_pMemberVariableInfo, 1 }))
  {
    return VariableInfoExtender{ nullptr };
  }

  return VariableInfoExtender{ pInfo->GetVariables().back().get() };
}

FunctionInfoExtender TypeInfoExtender::AddFunction(std::unique_ptr<info::FunctionInfo> t_pMemberFunctionInfo)
{
  info::TypeInfo* const pInfo = GetTypeInfo();
  if (pInfo == nullptr)
  {
    return FunctionInfoExtender{ nullptr };
  }

  if (!pInfo->AddFunctions({ &t_pMemberFunctionInfo, 1 }))
  {
    return FunctionInfoExtender{ nullptr };
  }

  return FunctionInfoExtender{ pInfo->GetFunctions().back().get() };
}

info::TypeInfo* TypeInfoExtender::GetTypeInfo() const
{
  return static_cast<info::TypeInfo*>(m_pInfo);
}
}
