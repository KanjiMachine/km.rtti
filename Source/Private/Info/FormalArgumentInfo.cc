//!
//! @file   Info/FormalArgumentInfo.cc
//! @author KanjiMachine
//! @brief  Function formal argument info object.
//!

#include "Info/FormalArgumentInfo.h"

#include "Object.h"

namespace km::rtti::info
{
namespace detail_FormalArgumentInfo
{
static bool isDefaultValueCompatible(Object const& t_defaultValue, CvrType t_formalArgumentType)
{
  Type const type = t_formalArgumentType.GetUnqualifiedType();
  if (!type.IsValid() || type.IsVoid())
  {
    // Arguments cannot be of void or invalid type, so the default value is invalid for sure.
    return false;
  }

  if (t_formalArgumentType.IsReference())
  {
    // Parameters passed by reference will be casted according to their cv-qualifiers.
    if (t_formalArgumentType.IsVolatile())
    {
      if (t_formalArgumentType.IsConst())
      {
        return (t_defaultValue.ConstVolatileCast(type) != nullptr);
      }
      else
      {
        return (t_defaultValue.VolatileCast(type) != nullptr);
      }
    }
    else
    {
      if (t_formalArgumentType.IsConst())
      {
        return (t_defaultValue.ConstCast(type) != nullptr);
      }
      else
      {
        return (t_defaultValue.Cast(type) != nullptr);
      }
    }
  }
  else
  {
    // Parameters passed by value will be copied, so cv-cast is enough.
    return (t_defaultValue.ConstVolatileCast(type) != nullptr);
  }
}
}

FormalArgumentInfo::FormalArgumentInfo() :
  ExtendableInfo(),
  m_type(),
  m_name(),
  m_defaultValue()
{
}

FormalArgumentInfo::~FormalArgumentInfo()
{
  // Remove all the attached data while this info is still valid.
  RemoveAllData();
}

bool FormalArgumentInfo::SetType(CvrType t_type)
{
  if (m_type != t_type)
  {
    m_type = t_type;
    // Invalidate default value if incompatible with the new type.
    if (!detail_FormalArgumentInfo::isDefaultValueCompatible(m_defaultValue.Get(), m_type))
    {
      m_defaultValue.Invalidate();
    }
  }

  return true;
}

bool FormalArgumentInfo::SetName(std::string_view t_name)
{
  m_name = t_name;
  return true;
}

bool FormalArgumentInfo::SetDefaultValue(Object&& t_defaultValue)
{
  if (!t_defaultValue.IsEmpty() && !detail_FormalArgumentInfo::isDefaultValueCompatible(t_defaultValue, m_type))
  {
    // The new default value is not compatible with the formal argument's type.
    return false;
  }

  m_defaultValue.Set(std::move(t_defaultValue));
  return true;
}

bool FormalArgumentInfo::ExecuteDataHandler(DataHandler const& t_dataHandler, Object const& t_data, bool t_isAdded)
{
  // There's no data handler callback for formal arguments, but we can still attach data to them.
  return true;
}

FormalArgumentInfo::DefaultValue::DefaultValue() :
  m_pObject(std::make_unique<Object>())
{
}

FormalArgumentInfo::DefaultValue::~DefaultValue()
{
  Invalidate();
}

void FormalArgumentInfo::DefaultValue::Set(Object&& t_object)
{
  Invalidate();
  *m_pObject = std::move(t_object);
  Type const type = m_pObject->GetType();
  if (type.IsValid())
  {
    // Register a cleanup handler with the default value's type.
    type.m_pInfo->AddCleanupHandler(this);
  }

}

void FormalArgumentInfo::DefaultValue::Invalidate()
{
  Type const type = m_pObject->GetType();
  if (type.IsValid())
  {
    // Remove the cleanup handler from the default value's type.
    type.m_pInfo->RemoveCleanupHandler(this);
  }

  m_pObject->Destroy();
}

void FormalArgumentInfo::DefaultValue::SafeInfoCleanupCallback(SafeInfo& /*t_info*/)
{
  m_pObject->Destroy();
}
}
