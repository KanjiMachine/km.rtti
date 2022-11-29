//!
//! @file   KM/RTTI/Extenders/FormalArgumentInfoExtender.h
//! @author KanjiMachine
//! @brief  Extender for formal arguments.
//!

#pragma once

#include "InfoExtender.h"

// C++
#include <type_traits>
#include <utility>

namespace km::rtti
{
class Object;
}

namespace km::rtti::info
{
class FormalArgumentInfo;
}

namespace km::rtti::extenders
{
//! @brief Extender for formal arguments.
class KM_RTTI_API FormalArgumentInfoExtender : public InfoExtender
{
public:
  //! @brief Create a formal argument extender.
  //! @param t_pInfo The formal argument info object to extend.
  //! @param t_pOwner The extender that will own the changes introduced by this extender; if nullptr, then this extender will own the changes.
  explicit FormalArgumentInfoExtender(info::FormalArgumentInfo* t_pInfo, InfoExtender const* t_pOwner = nullptr);

  FormalArgumentInfoExtender(FormalArgumentInfoExtender const&) = delete;
  FormalArgumentInfoExtender(FormalArgumentInfoExtender&&) = delete;
  virtual ~FormalArgumentInfoExtender();

  //! @brief Set the name of the formal argument.
  //! @param t_name The name of the formal argument.
  //! @return true on success; false otherwise.
  bool SetName(std::string_view t_name);

  //! @brief Set the default value for the formal argument.
  //! @param t_defaultValue An object containing the default value for the formal argument.
  //! @return true on success; false otherwise.
  bool SetDefaultValue(Object&& t_defaultValue);

  //! @brief Set the default value for the formal argument.
  //! The value will be constructed in place.
  //! @param t_args The arguments forwarded to the default value's constructor.
  //! @return true on success; false otherwise.
  template<typename TDefaultValue, typename ...TArgs>
  bool SetDefaultValue(std::in_place_type_t<TDefaultValue>, TArgs&& ...t_args);

  FormalArgumentInfoExtender& operator=(FormalArgumentInfoExtender const&) = delete;
  FormalArgumentInfoExtender& operator=(FormalArgumentInfoExtender&&) = delete;

protected:
  info::FormalArgumentInfo* GetInfo() const { return static_cast<info::FormalArgumentInfo*>(InfoExtender::GetInfo()); }
};
}

#include "FormalArgumentInfoExtender.inl"
