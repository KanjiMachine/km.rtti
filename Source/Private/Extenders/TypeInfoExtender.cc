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
TypeInfoExtender::TypeInfoExtender(info::TypeInfo* t_pInfo, InfoExtender const* t_pOwner) :
  InfoExtender(t_pInfo, t_pOwner)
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
  return VariableInfoExtender{ AddVariableInfo(std::move(t_pMemberVariableInfo)), GetOwner() };
}

FunctionInfoExtender TypeInfoExtender::AddFunction(std::unique_ptr<info::FunctionInfo> t_pMemberFunctionInfo)
{
  return FunctionInfoExtender{ AddFunctionInfo(std::move(t_pMemberFunctionInfo)), GetOwner() };
}

info::VariableInfo* TypeInfoExtender::AddVariableInfo(std::unique_ptr<info::VariableInfo> t_pMemberVariableInfo)
{
  info::TypeInfo* const pInfo = GetTypeInfo();
  if (pInfo == nullptr)
  {
    return nullptr;
  }

  if (!pInfo->AddVariables({ &t_pMemberVariableInfo, 1 }, GetOwner() ))
  {
    return nullptr;
  }

  return pInfo->GetVariables().back().data.get();
}

info::FunctionInfo* TypeInfoExtender::AddFunctionInfo(std::unique_ptr<info::FunctionInfo> t_pMemberFunctionInfo)
{
  info::TypeInfo* const pInfo = GetTypeInfo();
  if (pInfo == nullptr)
  {
    return nullptr;
  }

  if (!pInfo->AddFunctions({ &t_pMemberFunctionInfo, 1 }, GetOwner()))
  {
    return nullptr;
  }

  return pInfo->GetFunctions().back().data.get();
}
}
