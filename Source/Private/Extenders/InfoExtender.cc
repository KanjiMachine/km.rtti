//!
//! @file   Extenders/InfoExtender.cc
//! @author KanjiMachine
//! @brief  Info extension mechanism.
//!

#include "Extenders/InfoExtender.h"

#include "Info/Data.h"

namespace km::rtti::extenders
{
InfoExtender::InfoExtender(info::BaseInfo* t_pInfo, InfoExtender const* t_pOwner) :
  m_pInfo(nullptr),
  m_pOwner(t_pOwner ? t_pOwner : this)
{
  RefreshInfo(t_pInfo);
}

InfoExtender::~InfoExtender()
{
  if (m_pInfo)
  {
    m_pInfo->RemoveCleanupHandler(*this);
    // If this extender owns the extensions, then remove all of them.
    if (this == m_pOwner)
    {
      m_pInfo->RemoveExtensions(*this);
    }
  }
}

bool InfoExtender::AddCustomData(Uuid t_dataUuid, Object&& t_dataObject)
{
  return AddDataInternal(t_dataUuid, std::move(t_dataObject), nullptr);
}

void InfoExtender::RefreshInfo(info::BaseInfo* t_pInfo)
{
  if (m_pInfo == nullptr)
  {
    m_pInfo = t_pInfo;
    // Register a cleanup handler that will automatically reset the pointer if the info is deleted before this extender.
    m_pInfo->AddCleanupHandler(*this);
  }
}

bool InfoExtender::AddDataInternal(Uuid t_dataUuid, Object&& t_dataObject, info::DataHandler const* t_pDataHandler)
{
  if (m_pInfo == nullptr)
  {
    return false;
  }

  return m_pInfo->AddData(t_dataUuid, { std::move(t_dataObject), t_pDataHandler, m_pOwner });
}

void InfoExtender::InfoCleanupCallback(info::BaseInfo& t_info)
{
  if (m_pInfo == &t_info)
  {
    m_pInfo = nullptr;
  }
}
}
