//!
//! @file   KM/RTTI/Extenders/InfoExtender.h
//! @author KanjiMachine
//! @brief  Info extension mechanism.
//!

#pragma once

#include "../Info/BaseInfo.h"

// KM.Common
#include <KM/Uuid.h>

namespace km::rtti
{
class Object;
}

namespace km::rtti::info
{
struct DataHandler;
}

namespace km::rtti::extenders
{
class KM_RTTI_API InfoExtender : private info::ICleanupHandler
{
public:
  explicit InfoExtender(info::BaseInfo* t_info, InfoExtender const* t_pOwner = nullptr);

  InfoExtender(InfoExtender const&) = delete;
  InfoExtender(InfoExtender&&) = delete;
  virtual ~InfoExtender();

  template<typename TDataClass, typename ...TArgs>
  bool AddData(TArgs&& ...t_args);

  bool AddCustomData(Uuid t_dataUuid, Object&& t_dataObject);

  explicit operator bool() const { return (m_pInfo != nullptr); }

  InfoExtender& operator=(InfoExtender const&) = delete;
  InfoExtender& operator=(InfoExtender&&) = delete;

protected:
  info::BaseInfo*     GetInfo() const  { return m_pInfo; }
  InfoExtender const* GetOwner() const { return m_pOwner; }
  void                RefreshInfo(info::BaseInfo* t_pInfo);

private:
  bool AddDataInternal(Uuid t_dataUuid, Object&& t_dataObject, info::DataHandler const* t_pDataHandler);

  // ICleanupHandler
  virtual void InfoCleanupCallback(info::BaseInfo& t_info) override;
  // ~ICleanupHandler

private:
  info::BaseInfo*     m_pInfo;
  InfoExtender const* m_pOwner;
};
}

#include "InfoExtender.inl"
