//!
//! @file   KM/RTTI/Extenders/FunctionInfoExtender.h
//! @author KanjiMachine
//! @brief  FunctionInfo extension mechanism.
//!

#pragma once

#include "InfoExtender.h"

// C++
#include <cstddef>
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

  //! Mark the function as a converter function.
  //! If the function is a converting constructor or a conversion operator then it can be used when performing type conversions with Object::Convert().
  bool MarkAsConverter();

  //! @brief Get the next formal argument.
  //! @return An extender object for the formal argument on success; an invalid extender otherwise.
  FormalArgumentInfoExtender GetNextFormalArgument();

  //! @brief Get the next formal argument and set its name at the same time.
  //! @param t_name The name to assign to the formal argument.
  //! @return An extender object for the formal argument on success; an invalid extender otherwise.
  FormalArgumentInfoExtender GetNextFormalArgument(std::string_view t_name);

private:
  info::FunctionInfo* GetInfo() const;

private:
  std::size_t m_nextFormalArgumentIndex;
};
}
