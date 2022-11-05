//!
//! @file   Details/FunctionTraits.inl
//! @author KanjiMachine
//! @brief  Function traits helpers.
//!

#pragma once

#include "FunctionTraits.h"

#include "Type.h"
#include "Info/FormalArgumentInfo.h"
#include "Info/FunctionInfo.h"

// @todo We should probably move all the function traits checks here.

namespace km::rtti::detail_rtti
{
bool isGlobal(info::FunctionInfo const& t_info)
{
  return !t_info.objectType.IsValid();
}

bool isMember(info::FunctionInfo const& t_info)
{
  return t_info.objectType.IsValid();
}

bool isStaticMember(info::FunctionInfo const& t_info)
{
  return isMember(t_info)
    && (t_info.traits & info::FunctionInfo::ETrait::Static);
}

bool isNonStaticMember(info::FunctionInfo const& t_info)
{
  return isMember(t_info)
    && !(t_info.traits & info::FunctionInfo::ETrait::Static);
}

bool isConst(info::FunctionInfo const& t_info)
{
  return isNonStaticMember(t_info)
    && (t_info.traits & info::FunctionInfo::ETrait::Const);
}

bool isVolatile(info::FunctionInfo const& t_info)
{
  return isNonStaticMember(t_info)
    && (t_info.traits & info::FunctionInfo::ETrait::Volatile);
}

bool isConstructor(info::FunctionInfo const& t_info)
{
  return isStaticMember(t_info)
    && (t_info.returnType == CvrType{ t_info.objectType });
}

bool canBeConvertingConstructor(info::FunctionInfo const& t_info)
{
  if (!isConstructor(t_info) || (t_info.formalArguments.size() != 1))
  {
    return false;
  }

  info::FormalArgumentInfo const* const pArgumentInfo = t_info.formalArguments[0].get();
  if (pArgumentInfo == nullptr)
  {
    return false;
  }

  // The argument must be passed either by value or const lvalue reference.
  CvrType const argumentType = pArgumentInfo->GetType();
  return argumentType.IsValid()
    && argumentType.GetUnqualifiedType() != t_info.objectType
    && ((argumentType == CvrType{ argumentType.GetUnqualifiedType() }) || (argumentType == CvrType{ argumentType.GetUnqualifiedType(), true, false, true, false }));
}

bool isConvertingConstructor(info::FunctionInfo const& t_info)
{
  // Checking the traits first is faster if it's not a converter.
  return (t_info.traits & info::FunctionInfo::ETrait::Converter)
    && canBeConvertingConstructor(t_info);
}

bool canBeConversionOperator(info::FunctionInfo const& t_info)
{
  return isNonStaticMember(t_info)
    && t_info.formalArguments.empty()
    && (t_info.returnType.GetUnqualifiedType() != t_info.objectType)
    && (t_info.returnType == CvrType{ t_info.returnType.GetUnqualifiedType() });
}

bool isConversionOperator(info::FunctionInfo const& t_info)
{
  // Checking the traits first is faster if it's not a converter.
  return (t_info.traits & info::FunctionInfo::ETrait::Converter)
    && canBeConversionOperator(t_info);
}
}
