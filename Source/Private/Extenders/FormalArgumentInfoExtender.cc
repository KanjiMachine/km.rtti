//!
//! @file   Extenders/FormalArgumentInfoExtender.cc
//! @author KanjiMachine
//! @brief  FormalArgumentInfo extension mechanism.
//!

#include "Extenders/FormalArgumentInfoExtender.h"

#include "Info/FormalArgumentInfo.h"

namespace km::rtti::extenders
{
FormalArgumentInfoExtender::FormalArgumentInfoExtender(info::FormalArgumentInfo* t_pInfo, InfoExtender const* t_pOwner) :
  InfoExtender(t_pInfo, t_pOwner)
{
}

FormalArgumentInfoExtender::~FormalArgumentInfoExtender()
{
}

bool FormalArgumentInfoExtender::SetName(std::string_view t_name)
{
  info::FormalArgumentInfo* const pInfo = GetInfo();
  if (pInfo == nullptr)
  {
    return false;
  }

  return pInfo->SetName(t_name);
}

bool FormalArgumentInfoExtender::SetDefaultValue(Object&& t_defaultValue)
{
  info::FormalArgumentInfo* const pInfo = GetInfo();
  if (pInfo == nullptr)
  {
    return false;
  }

  return pInfo->SetDefaultValue(std::move(t_defaultValue), GetOwner());
}
}
