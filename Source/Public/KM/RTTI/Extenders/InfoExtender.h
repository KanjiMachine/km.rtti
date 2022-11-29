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
//! @brief Generic extender class for info objects.
//! Extenders provide a safe interface to add "extensions" to an info object and manage the ownership of such extensions.
//! Extenders might be "owning" or "non-owning": when an owning extender is deleted, all the extensions it owns will be automatically removed from the target info object.
//! Not all the information stored in an info object has an owner, so it's possible that some extensions added through the extender won't be removed upon destruction.
class KM_RTTI_API InfoExtender : private info::ICleanupHandler
{
public:
  //! @brief Create an extender.
  //! @param t_pInfo The info object to extend.
  //! @param t_pOwner The extender that will own the changes introduced by this extender (non-owning extender); if nullptr, then this extender will own the changes (owning extender).
  explicit InfoExtender(info::BaseInfo* t_pInfo, InfoExtender const* t_pOwner = nullptr);

  InfoExtender(InfoExtender const&) = delete;
  InfoExtender(InfoExtender&&) = delete;
  virtual ~InfoExtender();

  //! @brief Add custom data to this info.
  //! @tparam TDataClass The data class template to use.
  //! @param t_args Parameters to forward to the data object constructor.
  //! @return true on success; false otherwise.
  template<typename TDataClass, typename ...TArgs>
  bool AddData(TArgs&& ...t_args);

  //! @brief Add custom data to this info.
  //! @param t_dataUuid Unique identifier for the data to add.
  //! @param t_dataObject The data's value.
  //! @return true on success; false otherwise.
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
