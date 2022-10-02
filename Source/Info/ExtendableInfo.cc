//!
//! @file   ExtendableInfo.cc
//! @author KanjiMachine
//! @brief  Base class for info objects that can be extended with arbitrary data.
//!

#include "ExtendableInfo.h"

#include "TypeInfo.h"

#include "Object.h"

namespace km::rtti::info
{
ExtendableInfo::ExtendableInfo(FnDataHandler t_fnDataHandler) :
  m_fnDataHandler(t_fnDataHandler),
  m_data()
{
}

ExtendableInfo::~ExtendableInfo()
{
  for (auto it = m_data.cbegin(); it != m_data.cend();)
  {
    Type const dataType = it->second.first.GetType();
    if (dataType.IsValid())
    {
      // Remove the registered cleanup handler for the object's type (if still present).
      dataType.m_pInfo->RemoveHandler({ &SafeInfoHandler, this });
    }

    it = RemoveData(it);
  }
}

bool ExtendableInfo::AddData(Uuid t_dataUuid, Object&& t_data, DataHandler const* t_pHandler)
{
  Type const dataType = t_data.GetType();
  if (!dataType.IsValid())
  {
    // Cannot add empty data.
    return false;
  }

  auto const [ it, wasAdded ] = m_data.try_emplace(t_dataUuid, std::make_pair(std::move(t_data), t_pHandler));
  if (!wasAdded)
  {
    return false;
  }

  if (!InvokeDataHandler(it, true))
  {
    // The data handler refused the attachment.
    // Remove the data from this info.
    m_data.erase(t_dataUuid);
    return false;
  }

  // Register the cleanup handler.
  // The same handler won't be registered twice for the same type.
  dataType.m_pInfo->AddHandler({ &SafeInfoHandler, this });

  return true;
}

bool ExtendableInfo::RemoveData(Uuid t_dataUuid)
{
  auto const it = m_data.find(t_dataUuid);
  if (it == m_data.cend())
  {
    return false;
  }

  Type const dataType = it->second.first.GetType();
  RemoveData(it);

  // If this was the last object of its type then we need to remove the cleanup handler as well.
  bool shouldRemoveCleanupHandler = true;
  for (auto const& [ id, info ] : m_data)
  {
    if (info.first.GetType() == dataType)
    {
      // There's another data object with the same type.
      // Don't remove the cleanup handler.
      shouldRemoveCleanupHandler = false;
      break;
    }
  }
  if (shouldRemoveCleanupHandler)
  {
    dataType.m_pInfo->RemoveHandler({ &SafeInfoHandler, this });
  }

  return true;
}

Object ExtendableInfo::GetData(Uuid t_dataUuid) const
{
  auto const it = m_data.find(t_dataUuid);
  if (it != m_data.cend())
  {
    return it->second.first.ConstReference();
  }

  return {};
}

bool ExtendableInfo::InvokeDataHandler(DataMap::const_iterator t_iterator, bool t_isAdded)
{
  if (m_fnDataHandler && (t_iterator != m_data.cend()) && (t_iterator->second.second))
  {
    return m_fnDataHandler(*this, *t_iterator->second.second, t_iterator->second.first, t_isAdded);
  }

  return true;
}

ExtendableInfo::DataMap::iterator ExtendableInfo::RemoveData(DataMap::const_iterator t_iterator)
{
  // The return type on removal is irrelevant.
  InvokeDataHandler(t_iterator, false);
  return m_data.erase(t_iterator);
}

void ExtendableInfo::RemoveDataByType(Type t_type)
{
  for (auto it = m_data.cbegin(); it != m_data.cend();)
  {
    if (it->second.first.GetType() == t_type)
    {
      // Remove this object.
      it = RemoveData(it);
    }
    else
    {
      // Keep this object.
      ++it;
    }
  }

  // Remove the previously registered cleanup handler (if still present).
  t_type.m_pInfo->RemoveHandler({ &SafeInfoHandler, this });
}

void ExtendableInfo::SafeInfoHandler(SafeInfo& t_info, void* t_pState)
{
  static_cast<ExtendableInfo*>(t_pState)->RemoveDataByType({ &static_cast<TypeInfo&>(t_info) });
}

ExtendableSafeInfo::ExtendableSafeInfo(FnDataHandler t_fnDataHandler) :
  ExtendableInfo(t_fnDataHandler),
  SafeInfo()
{
}

ExtendableSafeInfo::~ExtendableSafeInfo()
{
}
}
