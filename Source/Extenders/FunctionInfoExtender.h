//!
//! @file   FunctionInfoExtender.h
//! @author KanjiMachine
//! @brief  FunctionInfo extension mechanism.
//!

#pragma once

#include "InfoExtender.h"

// C++
#include <string_view>

namespace km::rtti::info
{
struct FunctionInfo;
}

namespace km::rtti::extenders
{
class FormalArgumentInfoExtender;
}

namespace km::rtti::extenders
{

//! @brief Class that provides a mechanism to extend existing FunctionInfo objects with info that cannot be retrieved automatically.
//! This class can be used also to attach custom data to a FunctionInfo object.
class KM_RTTI_API FunctionInfoExtender : public InfoExtender
{
public:
  explicit FunctionInfoExtender(info::FunctionInfo* t_pInfo);
  ~FunctionInfoExtender();

  FormalArgumentInfoExtender AddFormalArgument(std::string_view t_name);

private:
  info::FunctionInfo* GetInfo() const;
};
}
