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
  ExtendableInfo(nullptr), // Callbacks are not supported for formal arguments info.
  m_type(),
  m_name(),
  m_pDefaultValue(std::make_unique<Object>())
{
}

FormalArgumentInfo::~FormalArgumentInfo()
{
  InvalidateDefaultValue();
}

bool FormalArgumentInfo::SetType(CvrType t_type)
{
  if (m_type != t_type)
  {
    m_type = t_type;
    // Invalidate default value if incompatible with the new type.
    if (!detail_FormalArgumentInfo::isDefaultValueCompatible(*m_pDefaultValue, m_type))
    {
      InvalidateDefaultValue();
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

  InvalidateDefaultValue();
  *m_pDefaultValue = std::move(t_defaultValue);

  Type const type = m_pDefaultValue->GetType();
  if (type.IsValid())
  {
    // Register a cleanup handler with the default value's type.
    type.m_pInfo->AddHandler({ &SafeInfoHandler, this });
  }

  return true;
}

void FormalArgumentInfo::InvalidateDefaultValue()
{
  Type const type = m_pDefaultValue->GetType();
  if (type.IsValid())
  {
    // Remove the cleanup handler from the default value's type.
    type.m_pInfo->RemoveHandler({ &SafeInfoHandler, this });
  }

  m_pDefaultValue->Destroy();
}

void FormalArgumentInfo::SafeInfoHandler(SafeInfo& t_info, void* t_pState)
{
  // Destroy the default value.
  static_cast<FormalArgumentInfo*>(t_pState)->m_pDefaultValue->Destroy();
}
}
