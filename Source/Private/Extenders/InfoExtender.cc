//!
//! @file   Extenders/InfoExtender.cc
//! @author KanjiMachine
//! @brief  Info extension mechanism.
//!

#include "Extenders/InfoExtender.h"

#include "Info/BaseInfo.h"
#include "Info/Data.h"

namespace km::rtti::extenders
{
InfoExtender::InfoExtender(info::BaseInfo* t_pInfo) :
  m_pInfo(t_pInfo)
{
}

InfoExtender::~InfoExtender()
{
}

bool InfoExtender::AddCustomData(Uuid t_dataUuid, Object&& t_dataObject)
{
  return AddDataInternal(t_dataUuid, std::move(t_dataObject), nullptr);
}

bool InfoExtender::AddDataInternal(Uuid t_dataUuid, Object&& t_dataObject, info::DataHandler const* t_pDataHandler)
{
  if (m_pInfo == nullptr)
  {
    return false;
  }

  return m_pInfo->AddData(t_dataUuid, { std::move(t_dataObject), t_pDataHandler });
}
}
