//!
//! @file   Extenders/FunctionInfoExtender.cc
//! @author KanjiMachine
//! @brief  FunctionInfo extension mechanism.
//!

#include "Extenders/FunctionInfoExtender.h"

#include "Details/FunctionTraits.h"
#include "Extenders/FormalArgumentInfoExtender.h"
#include "Info/FormalArgumentInfo.h"
#include "Info/FunctionInfo.h"

namespace km::rtti::extenders
{
FunctionInfoExtender::FunctionInfoExtender(info::FunctionInfo* t_pInfo, InfoExtender const* t_pOwner) :
  InfoExtender(t_pInfo, t_pOwner),
  m_nextFormalArgumentIndex(0)
{
}

FunctionInfoExtender::~FunctionInfoExtender()
{
}

bool FunctionInfoExtender::MarkAsConverter()
{
  info::FunctionInfo* const pInfo = GetInfo();
  if (pInfo == nullptr)
  {
    return false;
  }

  // Only constructors or potential conversion operators can be marked as converters.
  if (!detail_rtti::canBeConvertingConstructor(*pInfo) && !detail_rtti::canBeConversionOperator(*pInfo))
  {
    // This function cannot be a converter.
    return false;
  }

  return pInfo->SetTraits(pInfo->GetTraits() | info::EFunctionTrait::Converter);
}

FormalArgumentInfoExtender FunctionInfoExtender::AddFormalArgument()
{
  return FormalArgumentInfoExtender{ AddFormalArgumentInfo(), GetOwner() };
}

FormalArgumentInfoExtender FunctionInfoExtender::AddFormalArgument(std::string_view t_name)
{
  info::FormalArgumentInfo* const pFormalArgumentInfo = AddFormalArgumentInfo();
  if (pFormalArgumentInfo)
  {
    pFormalArgumentInfo->SetName(t_name);
  }
  return FormalArgumentInfoExtender{ pFormalArgumentInfo, GetOwner() };
}

FormalArgumentInfoExtender FunctionInfoExtender::GetNextFormalArgument()
{
  return FormalArgumentInfoExtender{ GetNextFormalArgumentInfo(), GetOwner() };
}

FormalArgumentInfoExtender FunctionInfoExtender::GetNextFormalArgument(std::string_view t_name)
{
  info::FormalArgumentInfo* const pFormalArgumentInfo = GetNextFormalArgumentInfo();
  if (pFormalArgumentInfo)
  {
    pFormalArgumentInfo->SetName(t_name);
  }
  return FormalArgumentInfoExtender{ pFormalArgumentInfo, GetOwner() };
}

info::FormalArgumentInfo* FunctionInfoExtender::AddFormalArgumentInfo()
{
  info::FunctionInfo* const pInfo = GetInfo();
  if (pInfo == nullptr)
  {
    return nullptr;
  }

  auto pNewFormalArgumentInfo = std::make_unique<info::FormalArgumentInfo>();
  if (!pInfo->AddFormalArguments({ &pNewFormalArgumentInfo , 1 }, GetOwner()))
  {
    return nullptr;
  }

  return pInfo->GetFormalArguments().back().data.get();
}

info::FormalArgumentInfo* FunctionInfoExtender::GetNextFormalArgumentInfo()
{
  info::FunctionInfo* const pInfo = GetInfo();
  if (pInfo == nullptr)
  {
    return nullptr;
  }

  if (m_nextFormalArgumentIndex >= pInfo->GetFormalArguments().size())
  {
    return nullptr;
  }

  return pInfo->GetFormalArguments()[m_nextFormalArgumentIndex++].data.get();
}

void FunctionInfoExtender::ResetFormalArgumentCounter()
{
  m_nextFormalArgumentIndex = 0;
}
}
