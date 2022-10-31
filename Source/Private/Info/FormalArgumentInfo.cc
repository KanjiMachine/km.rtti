//!
//! @file   Info/FormalArgumentInfo.cc
//! @author KanjiMachine
//! @brief  Function formal argument info object.
//!

#include "Info/FormalArgumentInfo.h"

namespace km::rtti::info
{
FormalArgumentInfo::FormalArgumentInfo(CvrType t_type) :
  ExtendableInfo(nullptr), // Callbacks are not supported for formal arguments info.
  m_type(t_type),
  m_name(),
  m_defaultValue()
{
}

FormalArgumentInfo::~FormalArgumentInfo()
{
  SetDefaultValue({});
}

void FormalArgumentInfo::SetDefaultValue(Object&& t_defaultValue)
{
  Type type = m_defaultValue.GetType();
  if (type.IsValid())
  {
    // Remove the cleanup handler from the default value's type.
    type.m_pInfo->RemoveHandler({ &SafeInfoHandler, this });
  }

  m_defaultValue = std::move(t_defaultValue);
  type = m_defaultValue.GetType();

  if (type.IsValid())
  {
    // Register a cleanup handler with the default value's type.
    type.m_pInfo->AddHandler({ &SafeInfoHandler, this });
  }
}

void FormalArgumentInfo::SafeInfoHandler(SafeInfo& t_info, void* t_pState)
{
  // Destroy the default value.
  static_cast<FormalArgumentInfo*>(t_pState)->m_defaultValue.Destroy();
}
}
