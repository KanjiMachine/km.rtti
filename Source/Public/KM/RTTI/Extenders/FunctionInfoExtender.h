//!
//! @file   KM/RTTI/Extenders/FunctionInfoExtender.h
//! @author KanjiMachine
//! @brief  Extender for functions.
//!

#pragma once

#include "InfoExtender.h"

// C++
#include <cstddef>
#include <string_view>

namespace km::rtti::info
{
class FunctionInfo;
}

namespace km::rtti::extenders
{
class FormalArgumentInfoExtender;
}

namespace km::rtti::extenders
{
//! @brief Extender for functions.
class KM_RTTI_API FunctionInfoExtender : public InfoExtender
{
public:
  //! @brief Create a function extender.
  //! @param t_pInfo The function info object to extend.
  //! @param t_pOwner The extender that will own the changes introduced by this extender; if nullptr, then this extender will own the changes.
  explicit FunctionInfoExtender(info::FunctionInfo* t_pInfo, InfoExtender const* t_pOwner = nullptr);

  FunctionInfoExtender(FunctionInfoExtender const&) = delete;
  FunctionInfoExtender(FunctionInfoExtender&&) = delete;
  virtual ~FunctionInfoExtender();

  //! Mark the function as a converter function.
  //! If the function is a converting constructor or a conversion operator then it can be used when performing type conversions with Object::Convert().
  //! @return true on succes; false otherwise.
  bool MarkAsConverter();

  //! @brief Add a new formal argument.
  //! This extender will own the changes introduced by the result extender.
  //! @return An extender object for the new formal argument on success; an invalid extender otherwise.
  FormalArgumentInfoExtender AddFormalArgument();

  //! @brief Add a new formal argument and set its name at the same time.
  //! This extender will own the changes introduced by the result extender.
  //! @param t_name The name of the new formal argument.
  //! @return An extender object for the new formal argument on success; an invalid extender otherwise.
  FormalArgumentInfoExtender AddFormalArgument(std::string_view t_name);

  //! @brief Get the next formal argument.
  //! This extender will own the changes introduced by the result extender.
  //! @return An extender object for the formal argument on success; an invalid extender otherwise.
  FormalArgumentInfoExtender GetNextFormalArgument();

  //! @brief Get the next formal argument and set its name at the same time.
  //! This extender will own the changes introduced by the result extender.
  //! @param t_name The name to assign to the formal argument.
  //! @return An extender object for the formal argument on success; an invalid extender otherwise.
  FormalArgumentInfoExtender GetNextFormalArgument(std::string_view t_name);

  FunctionInfoExtender& operator=(FunctionInfoExtender const&) = delete;
  FunctionInfoExtender& operator=(FunctionInfoExtender&&) = delete;

protected:
  info::FunctionInfo*       GetInfo() const { return static_cast<info::FunctionInfo*>(InfoExtender::GetInfo()); }
  info::FormalArgumentInfo* AddFormalArgumentInfo();
  info::FormalArgumentInfo* GetNextFormalArgumentInfo();

  void ResetFormalArgumentCounter();

private:
  std::size_t m_nextFormalArgumentIndex;
};
}
