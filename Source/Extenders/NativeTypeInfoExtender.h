//!
//! @file   NativeTypeInfoExtender.h
//! @author KanjiMachine
//! @brief  TypeInfo extension mechanism for native C++ types.
//!

#pragma once

#include "TypeInfoExtender.h"

// C++
#include <type_traits>
#include <tuple>
#include <vector>

//! @brief Define a static function that extends a native C++ type's info.
//! Use it like this:
//! KM_RTTI_EXTEND_NATIVE_TYPE(MyType, extender)
//! {
//!   // extender is an object of type NativeTypeInfoExtender<T>. Use its methods to add information about the type.
//! }
#define KM_RTTI_EXTEND_NATIVE_TYPE(type, extenderArgName) KM_RTTI_EXTEND_NATIVE_TYPE_INTERNAL(__COUNTER__, type, extenderArgName)
#define KM_RTTI_EXTEND_NATIVE_TYPE_INTERNAL(counter, type, extenderArgName) KM_RTTI_EXTEND_NATIVE_TYPE_INTERNAL_2(counter, type, extenderArgName)
#define KM_RTTI_EXTEND_NATIVE_TYPE_INTERNAL_2(counter, type, extenderArgName) \
  static void extenderFunction##counter(km::rtti::extenders::NativeTypeInfoExtender<type>); \
  static km::rtti::detail::TypeExtenderNode<type> s_extender##counter([]{ extenderFunction##counter(km::rtti::extenders::NativeTypeInfoExtender<type>()); }); \
  void extenderFunction##counter(km::rtti::extenders::NativeTypeInfoExtender<type> extenderArgName)

namespace km::rtti::info
{
struct FunctionInfo;
struct TypeInfo;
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

  template<typename U = T, typename = std::enable_if_t<std::is_enum_v<U>>>
  bool AddEnumerators(std::span<std::tuple<T, std::string_view> const> t_enumerators);

  template<typename ...TBaseTypes, typename U = T, typename = std::enable_if_t<std::is_class_v<U>>>
  bool AddBaseClasses();

  template<auto PVariable, typename U = T, typename = std::enable_if_t<std::is_class_v<U>>>
  VariableInfoExtender AddVariable(std::string_view t_name);

  template<auto PFunction, typename U = T, typename = std::enable_if_t<std::is_class_v<U>>>
  FunctionInfoExtender AddFunction(std::string_view t_name);

  using TypeInfoExtender::AddCustomData;
  using TypeInfoExtender::AddData;

private:
  template<typename U = T, typename = std::enable_if_t<std::is_enum_v<U>>>
  static bool GetEnumeratorsProperties(info::TypeInfo const&, void* t_pOut, operations::EEnumProperty t_property, std::size_t t_index);

  template<typename TBaseType, typename U = T, typename = std::enable_if_t<std::is_class_v<U>>>
  static void const* TypeCast(info::TypeInfo const&, Type t_type, bool t_castToBase, void const* t_pObject);

  template<auto PFunction, typename ...TArgs, std::size_t ...KIndexes>
  static operations::FunctionInvoke NonStaticInvokeProxy(km::traits::TypeList<TArgs...>, std::index_sequence<KIndexes...>);

  template<auto PFunction, typename ...TArgs, std::size_t ...KIndexes>
  static operations::FunctionInvoke StaticInvokeProxy(km::traits::TypeList<TArgs...>, std::index_sequence<KIndexes...>);
};
}

#include "NativeTypeInfoExtender.inl"
