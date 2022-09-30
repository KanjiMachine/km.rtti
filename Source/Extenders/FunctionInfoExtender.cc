//!
//! @file   FunctionInfoExtender.cc
//! @author KanjiMachine
//! @brief  FunctionInfo extension mechanism.
//!

#include "FunctionInfoExtender.h"

#include "FormalArgumentInfoExtender.h"

#include "Info/FormalArgumentInfo.h"
#include "Info/FunctionInfo.h"

namespace km::rtti::extenders
{
FunctionInfoExtender::FunctionInfoExtender(info::FunctionInfo* t_pInfo) :
  InfoExtender(t_pInfo)
{
}

FunctionInfoExtender::~FunctionInfoExtender()
{
}

FormalArgumentInfoExtender FunctionInfoExtender::AddFormalArgument(std::string_view t_name)
{
  info::FunctionInfo* const pInfo = GetInfo();
  if (pInfo == nullptr)
  {
    return FormalArgumentInfoExtender(nullptr);
  }

  // Check that there's no formal argument with the same name already registered.
  auto const it = std::find_if(
    pInfo->formalArguments.cbegin(),
    pInfo->formalArguments.cend(),
    [name = t_name](std::unique_ptr<info::FormalArgumentInfo> const& t_pInfo) { return t_pInfo->GetName() == name; }
  );
  if (it != pInfo->formalArguments.cend())
  {
    return FormalArgumentInfoExtender(nullptr);
  }

  pInfo->formalArguments.emplace_back(std::make_unique<info::FormalArgumentInfo>());
  info::FormalArgumentInfo& info = *(pInfo->formalArguments.back().get());
  info.SetName(t_name);
  return FormalArgumentInfoExtender(&info);
}

info::FunctionInfo* FunctionInfoExtender::GetInfo() const
{
  return static_cast<info::FunctionInfo*>(m_pInfo);
}
}
