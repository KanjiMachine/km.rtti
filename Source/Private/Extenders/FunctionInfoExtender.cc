//!
//! @file   Extenders/FunctionInfoExtender.cc
//! @author KanjiMachine
//! @brief  FunctionInfo extension mechanism.
//!

#include "Extenders/FunctionInfoExtender.h"

#include "Details/FunctionTraits.h"
#include "Extenders/FormalArgumentInfoExtender.h"
#include "Info/FormalArgumentInfo.h"
#include "Info/FunctionInfo.h"

namespace km::rtti::extenders
{
FunctionInfoExtender::FunctionInfoExtender(info::FunctionInfo* t_pInfo) :
  InfoExtender(t_pInfo),
  m_nextFormalArgumentIndex(0)
{
}

FunctionInfoExtender::~FunctionInfoExtender()
{
}

bool FunctionInfoExtender::MarkAsConverter()
{
  info::FunctionInfo* const pInfo = GetInfo();
  if (pInfo == nullptr)
  {
    return false;
  }

  // Only constructors or potential conversion operators can be marked as converters.
  if (!detail_rtti::canBeConvertingConstructor(*pInfo) && !detail_rtti::canBeConversionOperator(*pInfo))
  {
    // This function cannot be a converter.
    return false;
  }

  pInfo->traits.Add(info::FunctionInfo::ETrait::Converter);
  return true;
}

FormalArgumentInfoExtender FunctionInfoExtender::GetNextFormalArgument()
{
  info::FunctionInfo* const pInfo = GetInfo();
  if (pInfo == nullptr)
  {
    return FormalArgumentInfoExtender(nullptr);
  }

  if (m_nextFormalArgumentIndex >= pInfo->formalArguments.size())
  {
    // We reached the end of the formal arguments list.
    return FormalArgumentInfoExtender(nullptr);
  }

  return FormalArgumentInfoExtender(pInfo->formalArguments[m_nextFormalArgumentIndex++].get());
}

FormalArgumentInfoExtender FunctionInfoExtender::GetNextFormalArgument(std::string_view t_name)
{
  FormalArgumentInfoExtender extender = GetNextFormalArgument();
  extender.SetName(t_name);
  return extender;
}

info::FunctionInfo* FunctionInfoExtender::GetInfo() const
{
  return static_cast<info::FunctionInfo*>(m_pInfo);
}
}
