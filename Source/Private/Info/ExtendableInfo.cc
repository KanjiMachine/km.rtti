//!
//! @file   Info/ExtendableInfo.cc
//! @author KanjiMachine
//! @brief  Base class for info objects that can be extended with arbitrary data.
//!

#include "Info/ExtendableInfo.h"

#include "Object.h"
#include "Info/TypeInfo.h"

namespace km::rtti::info
{
ExtendableInfo::ExtendableInfo() :
  m_data()
{
}

ExtendableInfo::~ExtendableInfo()
{
  // @todo Assert if there's still attached data, as it means the derived class did not call RemoveAllData().
}

void ExtendableInfo::RemoveAllData()
{
  for (auto it = m_data.cbegin(); it != m_data.cend();)
  {
    // Remove this object.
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

  dataType.m_pInfo->AddCleanupHandler(this);
  return true;
}

bool ExtendableInfo::RemoveData(Uuid t_dataUuid)
{
  auto const it = m_data.find(t_dataUuid);
  if (it == m_data.cend())
  {
    return false;
  }

  RemoveData(it);
  return true;
}

Object ExtendableInfo::GetData(Uuid t_dataUuid) const
{
  auto const it = m_data.find(t_dataUuid);
  if (it != m_data.cend())
  {
    // Do not allow data to be modified.
    return it->second.first.ConstReference();
  }

  return {};
}

void ExtendableInfo::SafeInfoCleanupCallback(SafeInfo& t_info)
{
  RemoveDataByType(static_cast<TypeInfo*>(&t_info));
}

bool ExtendableInfo::InvokeDataHandler(DataMap::const_iterator t_iterator, bool t_isAdded)
{
  if ((t_iterator != m_data.cend()) && (t_iterator->second.second))
  {
    return ExecuteDataHandler(*t_iterator->second.second, t_iterator->second.first, t_isAdded);
  }

  return true;
}

ExtendableInfo::DataMap::iterator ExtendableInfo::RemoveData(DataMap::const_iterator t_iterator)
{
  // The return value is irrelevant during removal.
  InvokeDataHandler(t_iterator, false);

  // Remove the cleanup handler from the data object's type.
  Type const dataType = t_iterator->second.first.GetType();
  dataType.m_pInfo->RemoveCleanupHandler(this);

  // Erase the data from the map.
  return m_data.erase(t_iterator);
}

void ExtendableInfo::RemoveDataByType(Type t_type)
{
  // std::erase_if() with std::map is C++20 so we can't use it; we also need to perform some cleanup.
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
}
}
