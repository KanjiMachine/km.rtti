//!
//! @file   KM/RTTI/Extenders/NativeTypeInfoExtender.h
//! @author KanjiMachine
//! @brief  TypeInfo extension mechanism for native C++ types.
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
template<typename T>
class NativeTypeInfoExtender : protected TypeInfoExtender
{
public:
  explicit NativeTypeInfoExtender();
  NativeTypeInfoExtender(NativeTypeInfoExtender const&) = delete;
  NativeTypeInfoExtender(NativeTypeInfoExtender&&) = delete;
  ~NativeTypeInfoExtender();

  template<typename U = T, typename = std::enable_if_t<std::is_enum_v<U>>>
  bool AddEnumerators(Span<std::tuple<T, std::string_view> const> t_enumerators);

  template<typename ...TBaseTypes, typename U = T, typename = std::enable_if_t<std::is_class_v<U>>>
  bool SetBaseClasses();

  template<auto PVariable, typename U = T, typename = std::enable_if_t<std::is_class_v<U>>>
  VariableInfoExtender AddVariable(std::string_view t_name);

  template<auto PFunction, typename U = T, typename = std::enable_if_t<!std::is_void_v<U>>>
  FunctionInfoExtender AddFunction(std::string_view t_name);

  template<auto PFunction, typename U = T, typename = std::enable_if_t<!std::is_void_v<U>>>
  FunctionInfoExtender AddStaticFunction(std::string_view t_name);

  template<typename ...TArgs, typename U = T, typename = std::enable_if_t<!std::is_void_v<U>>>
  FunctionInfoExtender AddConstructor(std::string_view t_name);

  using TypeInfoExtender::AddData;
  using TypeInfoExtender::AddCustomData;

  void Refresh();

  NativeTypeInfoExtender& operator=(NativeTypeInfoExtender const&) = delete;
  NativeTypeInfoExtender& operator=(NativeTypeInfoExtender&&) = delete;

private:
  static info::TypeInfo* GetNativeInfo();

  template<typename U = T, typename = std::enable_if_t<std::is_enum_v<U>>>
  static bool EnumeratorsProperties(info::TypeInfo const&, void* t_pOut, operations::EEnumProperty t_property, std::size_t t_index);

  template<typename TBaseType, typename U = T, typename = std::enable_if_t<std::is_class_v<U>>>
  static void const volatile* TypeCast(info::TypeInfo const&, Type t_type, bool t_castToBase, void const volatile* t_pObject);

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
