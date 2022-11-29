//!
//! @file   KM/RTTI/Extenders/TypeInfoExtender.h
//! @author KanjiMachine
//! @brief  Extender for types.
//!

#pragma once

#include "InfoExtender.h"
#include "../Info/FunctionInfo.h"
#include "../Info/Operations.h"
#include "../Info/VariableInfo.h"

// KM.Common
#include <KM/Span.h>

namespace km::rtti::info
{
class TypeInfo;
struct BaseClassInfo;
}

namespace km::rtti::extenders
{
class FunctionInfoExtender;
class VariableInfoExtender;
}

namespace km::rtti::extenders
{
//! @brief Extender for types.
class KM_RTTI_API TypeInfoExtender : public InfoExtender
{
public:
  //! @brief Create a type extender.
  //! @param t_pInfo The type info object to extend.
  //! @param t_pOwner The extender that will own the changes introduced by this extender; if nullptr, then this extender will own the changes.
  explicit TypeInfoExtender(info::TypeInfo* t_pInfo, InfoExtender const* t_pOwner = nullptr);

  TypeInfoExtender(TypeInfoExtender const&) = delete;
  TypeInfoExtender(TypeInfoExtender&&) = delete;
  virtual ~TypeInfoExtender();

  //! @brief Specify the function that provides enumerators properties for this enum type.
  //! @param t_fnEnumeratorsProperties The new enumerators properties function.
  //! @return true on success; false otherwise.
  bool SetEnumeratorsProperties(operations::EnumeratorsProperties t_fnEnumeratorsProperties);

  //! @brief Set the base classes for this class type.
  //! @param t_baseClasses Span of base class info.
  //! @return true on success; false otherwise.
  bool SetBaseClasses(Span<info::BaseClassInfo const> t_baseClasses);

  //! @brief Add a member variable for this class type.
  //! This extender will own the changes introduced by the result extender.
  //! @return An extender for the new variable on success; an invalid extender otherwise.
  VariableInfoExtender AddVariable(std::unique_ptr<info::VariableInfo> t_pMemberVariableInfo);

  //! @brief Add a member function for this type.
  //! This extender will own the changes introduced by the result extender.
  //! @return An extender for the new function on success; an invalid extender otherwise.
  FunctionInfoExtender AddFunction(std::unique_ptr<info::FunctionInfo> t_pMemberFunctionInfo);

  //! @brief Get an extender for an existing variable.
  //! This extender will own the changes introduced by the result extender.
  //! @return A valid extender for the variable on success; an invalid extender otherwise.
  VariableInfoExtender GetVariable(std::size_t t_index);

  //! @brief Get an extender for an existing function.
  //! This extender will own the changes introduced by the result extender.
  //! @return A valid extender for the function on success; an invalid extender otherwise.
  FunctionInfoExtender GetFunction(std::size_t t_index);

  TypeInfoExtender& operator=(TypeInfoExtender const&) = delete;
  TypeInfoExtender& operator=(TypeInfoExtender&&) = delete;

protected:
  info::TypeInfo*     GetTypeInfo() const { return static_cast<info::TypeInfo*>(InfoExtender::GetInfo()); }
  info::VariableInfo* AddVariableInfo(std::unique_ptr<info::VariableInfo> t_pMemberVariableInfo);
  info::FunctionInfo* AddFunctionInfo(std::unique_ptr<info::FunctionInfo> t_pMemberFunctionInfo);
};
}
