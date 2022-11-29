//!
//! @file   KM/RTTI/Extenders/NativeTypeInfoExtender.h
//! @author KanjiMachine
//! @brief  Extender for native C++ types.
//!

#pragma once

#include "TypeInfoExtender.h"

// KM.Common
#include <KM/Span.h>

// C++
#include <type_traits>
#include <tuple>

namespace km::rtti::info
{
class TypeInfo;
}

namespace km::rtti::extenders
{
class FunctionInfoExtender;
class VariableInfoExtender;
}

namespace km::rtti::extenders
{
//! @brief Extender for native C++ types.
template<typename T>
class NativeTypeInfoExtender : protected TypeInfoExtender
{
public:
  //! @brief Create an owning native type extender.
  explicit NativeTypeInfoExtender();
  NativeTypeInfoExtender(NativeTypeInfoExtender const&) = delete;
  NativeTypeInfoExtender(NativeTypeInfoExtender&&) = delete;
  ~NativeTypeInfoExtender();

  //! @brief Add enumerators to this enumeration type.
  //! @param t_enumerators Span holding information about the enumerators to add, in the form of a Value-Name tuple.
  //! @return true on success; false otherwise.
  template<typename U = T, typename = std::enable_if_t<std::is_enum_v<U>>>
  bool AddEnumerators(Span<std::tuple<T, std::string_view> const> t_enumerators);

  //! @brief Set the base classes of this class type.
  //! @tparam TBaseTypes The base classes of this class type.
  //! @return true on success; false otherwise.
  template<typename ...TBaseTypes, typename U = T, typename = std::enable_if_t<std::is_class_v<U>>>
  bool SetBaseClasses();

  //! @brief Add a new variable to this class type.
  //! This extender will own the changes introduced by the result extender.
  //! @tparam PVariable Pointer to the member variable to add.
  //! @param t_name The name of the new variable.
  //! @return An extender for the new variable on success; an invalid extender otherwise.
  template<auto PVariable, typename U = T, typename = std::enable_if_t<std::is_class_v<U>>>
  VariableInfoExtender AddVariable(std::string_view t_name);

  //! @brief Add a new non-static member function to this type.
  //! This extender will own the changes introduced by the result extender.
  //! @tparam PFunction Pointer to the non-static member function (either internal or external) to add.
  //! @param t_name The name of the new function.
  //! @return An extender for the new function on success; an invalid extender otherwise.
  template<auto PFunction, typename U = T, typename = std::enable_if_t<!std::is_void_v<U>>>
  FunctionInfoExtender AddFunction(std::string_view t_name);

  //! @brief Add a new static member function to this type.
  //! This extender will own the changes introduced by the result extender.
  //! @tparam PFunction Pointer to the static member function (either internal or external) to add.
  //! @param t_name The name of the new function.
  //! @return An extender for the new function on success; an invalid extender otherwise.
  template<auto PFunction, typename U = T, typename = std::enable_if_t<!std::is_void_v<U>>>
  FunctionInfoExtender AddStaticFunction(std::string_view t_name);

  //! @brief Add a new constructor to this type.
  //! This extender will own the changes introduced by the result extender.
  //! @tparam TArgs Types of the constructor arguments.
  //! @param t_name The name of the new function.
  //! @return An extender for the new function on success; an invalid extender otherwise.
  template<typename ...TArgs, typename U = T, typename = std::enable_if_t<!std::is_void_v<U>>>
  FunctionInfoExtender AddConstructor(std::string_view t_name);

  //! @brief Get an extender for an existing variable.
  //! This extender will own the changes introduced by the result extender.
  //! @tparam PVariable Pointer to the member variable.
  //! @return A valid extender for the variable on success; an invalid extender otherwise.
  template<auto PVariable, typename U = T, typename = std::enable_if_t<std::is_class_v<U>>>
  VariableInfoExtender GetVariable();

  //! @brief Get an extender for an existing non-static member function.
  //! This extender will own the changes introduced by the result extender.
  //! @tparam PFunction Pointer to the non-static member function (either internal or external).
  //! @return A valid extender for the function on success; an invalid extender otherwise.
  template<auto PFunction, typename U = T, typename = std::enable_if_t<!std::is_void_v<U>>>
  FunctionInfoExtender GetFunction();

  //! @brief Get an extender for an existing static member function.
  //! This extender will own the changes introduced by the result extender.
  //! @tparam PFunction Pointer to the static member function (either internal or external).
  //! @return A valid extender for the function on success; an invalid extender otherwise.
  template<auto PFunction, typename U = T, typename = std::enable_if_t<!std::is_void_v<U>>>
  FunctionInfoExtender GetStaticFunction();

  //! @brief Get an extender for an existing constructor.
  //! This extender will own the changes introduced by the result extender.
  //! @tparam TArgs Types of the constructor arguments.
  //! @return A valid extender for the function on success; false otherwise.
  template<typename ...TArgs, typename U = T, typename = std::enable_if_t<!std::is_void_v<U>>>
  FunctionInfoExtender GetConstructor();

  using TypeInfoExtender::AddData;
  using TypeInfoExtender::AddCustomData;

  //! @brief Refresh the pointer to the type info object.
  //! This method is called automatically before the native extender function gets executed, to ensure that it points to the correct info object.
  void Refresh();

  NativeTypeInfoExtender& operator=(NativeTypeInfoExtender const&) = delete;
  NativeTypeInfoExtender& operator=(NativeTypeInfoExtender&&) = delete;

private:
  static info::TypeInfo* GetNativeInfo();

  template<typename TBaseType, typename U = T, typename = std::enable_if_t<std::is_class_v<U>>>
  static void const volatile* TypeCast(info::TypeInfo const&, Type t_type, bool t_castToBase, void const volatile* t_pObject);

  template<auto PVariable, typename U = T, typename = std::enable_if_t<std::is_class_v<U>>>
  static operations::VariableAccess MakeNonStaticAccessProxy();

  template<auto PFunction, typename ...TArgs, std::size_t ...KIndexes>
  static operations::FunctionInvoke MakeNonStaticInvokeProxy(km::traits::TypeList<TArgs...>, std::index_sequence<KIndexes...>);

  template<typename ...TArgs, std::size_t ...KIndexes>
  static operations::FunctionInvoke MakeConstructorProxy(km::traits::TypeList<TArgs...>, std::index_sequence<KIndexes...>);

  template<auto PVariable, typename U = T, typename = std::enable_if_t<std::is_class_v<U>>>
  info::VariableInfo* AddVariableInfo(std::string_view t_name);

  template<auto PFunction, typename U = T, typename = std::enable_if_t<!std::is_void_v<U>>>
  info::FunctionInfo* AddFunctionInfo(std::string_view t_name);

  template<auto PFunction, typename U = T, typename = std::enable_if_t<!std::is_void_v<U>>>
  info::FunctionInfo* AddStaticFunctionInfo(std::string_view t_name);

  template<typename ...TArgs, typename U = T, typename = std::enable_if_t<!std::is_void_v<U>>>
  info::FunctionInfo* AddConstructorInfo(std::string_view t_name);
};
}

#include "NativeTypeInfoExtender.inl"
