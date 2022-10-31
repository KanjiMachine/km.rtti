//!
//! @file   Extenders/FormalArgumentInfoExtender.cc
//! @author KanjiMachine
//! @brief  FormalArgumentInfo extension mechanism.
//!

#include "Extenders/FormalArgumentInfoExtender.h"

#include "Info/FormalArgumentInfo.h"

namespace km::rtti::extenders
{
FormalArgumentInfoExtender::FormalArgumentInfoExtender(info::FormalArgumentInfo* t_pInfo) :
  InfoExtender(t_pInfo)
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

  pInfo->SetName(t_name);
  return true;
}

bool FormalArgumentInfoExtender::SetDefaultValue(Object&& t_defaultValue)
{
  info::FormalArgumentInfo* const pInfo = GetInfo();
  if (pInfo == nullptr)
  {
    return false;
  }

  pInfo->SetDefaultValue(std::move(t_defaultValue));
  return true;
}

info::FormalArgumentInfo* FormalArgumentInfoExtender::GetInfo() const
{
  return static_cast<info::FormalArgumentInfo*>(m_pInfo);
}
}
