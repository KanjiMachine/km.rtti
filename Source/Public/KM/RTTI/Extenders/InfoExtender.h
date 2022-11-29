//!
//! @file   KM/RTTI/Extenders/InfoExtender.h
//! @author KanjiMachine
//! @brief  Info extension mechanism.
//!

#pragma once

// KM.Common
#include <KM/Uuid.h>

namespace km::rtti
{
class Object;
}

namespace km::rtti::info
{
class BaseInfo;
struct DataHandler;
}

namespace km::rtti::extenders
{
class KM_RTTI_API InfoExtender
{
public:
  explicit InfoExtender(info::BaseInfo* t_info);
  ~InfoExtender();

  template<typename TDataClass, typename ...TArgs>
  bool AddData(TArgs&& ...t_args);

  bool AddCustomData(Uuid t_dataUuid, Object&& t_dataObject);

  explicit operator bool() const { return (m_pInfo != nullptr); }

private:
  bool AddDataInternal(Uuid t_dataUuid, Object&& t_dataObject, info::DataHandler const* t_pDataHandler);

protected:
  info::BaseInfo* m_pInfo;
};
}

#include "InfoExtender.inl"
