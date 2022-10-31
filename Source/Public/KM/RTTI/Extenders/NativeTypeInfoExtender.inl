//!
//! @file   KM/RTTI/Extenders/NativeTypeInfoExtender.inl
//! @author KanjiMachine
//! @brief  TypeInfo extension mechanism for native C++ types.
//!

#pragma once

#include "NativeTypeInfoExtender.h"

#include "FunctionInfoExtender.h"
#include "VariableInfoExtender.h"
#include "../Info/FunctionInfo.h"
#include "../Info/VariableInfo.h"
#include "../System.h"

// KM.Common
#include <KM/SpanUtils.h>
#include <KM/Traits.h>

// C++
#include <array>
#include <memory>
#include <string_view>
#include <type_traits>

namespace km::rtti::extenders
{
template<typename T>
NativeTypeInfoExtender<T>::NativeTypeInfoExtender() :
  TypeInfoExtender(rtti::detail::SystemPrivate::GetTypeInfo<T>())
{
}

template<typename T>
template<typename, typename>
bool NativeTypeInfoExtender<T>::AddEnumerators(Span<std::tuple<T, std::string_view> const> t_enumerators)
{
  auto const pInfo = static_cast<rtti::detail::SystemPrivate::NativeEnumTypeInfo<T>*>(m_pInfo);
  if (pInfo == nullptr)
  {
    return false;
  }

  pInfo->enumeratorsInfo.reserve(pInfo->enumeratorsInfo.size() + t_enumerators.size());
  for (std::tuple<T, std::string_view> const& info : t_enumerators)
  {
    pInfo->enumeratorsInfo.push_back(info);
  }

  return TypeInfoExtender::SetEnumeratorsProperties(&GetEnumeratorsProperties<>);
}

template<typename T>
template<typename ...TBaseTypes, typename, typename>
bool NativeTypeInfoExtender<T>::AddBaseClasses()
{
  static_assert((std::is_base_of_v<TBaseTypes, T> && ...), "TBaseTypes must be base classes of type T. Make sure T is a complete type.");
  const std::array<info::BaseClassInfo, sizeof...(TBaseTypes)> baseTypes{ info::BaseClassInfo{ queryType<TBaseTypes>(), &TypeCast<TBaseTypes> }... };
  return TypeInfoExtender::AddBaseClasses(ToSpan(baseTypes));
}

template<typename T>
template<auto PVariable, typename, typename>
VariableInfoExtender NativeTypeInfoExtender<T>::AddVariable(std::string_view t_name)
{
  if (m_pInfo == nullptr)
  {
    return VariableInfoExtender(nullptr);
  }

  static_assert(PVariable != nullptr, "Pointer to member variable must be non-null.");
  using PointerType = decltype(PVariable);

  auto pVariableInfo = info::VariableInfoPointer(std::in_place, queryType<T>());
  pVariableInfo->name = t_name;
  if constexpr (std::is_member_object_pointer_v<PointerType>)
  {
    // Non-static member variable.
    pVariableInfo->traits = info::VariableInfo::ETrait::None;
    pVariableInfo->type = queryCvrType<typename km::traits::MemberObjectPointerTraits<PointerType>::Type>();
    pVariableInfo->fnAccess = [](info::VariableInfo const&, void const* t_pObject) -> void const* { return std::addressof(static_cast<T const*>(t_pObject)->*PVariable); };
  }
  else if constexpr (std::is_pointer_v<PointerType>)
  {
    // Static member variable.
    // Note that there's no way to verify that the variable is a static member variable (e.g. it could be a global one).
    pVariableInfo->traits = info::VariableInfo::ETrait::Static;
    pVariableInfo->type = queryCvrType<std::remove_pointer_t<PointerType>>();
    pVariableInfo->fnAccess = &rtti::detail::SystemPrivate::VariableAccessProxy<PVariable>;
  }
  else
  {
    static_assert(std::is_same_v<PointerType, PointerType>, "PVariable must be a (either static or non-static) member object pointer.");
  }

  return TypeInfoExtender::AddVariable(std::move(pVariableInfo));
}

template<typename T>
template<auto PFunction, typename, typename>
FunctionInfoExtender NativeTypeInfoExtender<T>::AddFunction(std::string_view t_name)
{
  if (m_pInfo == nullptr)
  {
    return FunctionInfoExtender(nullptr);
  }

  static_assert(PFunction != nullptr, "Pointer to member function must be non-null.");
  using PointerType = decltype(PFunction);

  auto pFunctionInfo = info::FunctionInfoPointer(std::in_place, queryType<T>());
  pFunctionInfo->name = t_name;
  if constexpr (std::is_member_function_pointer_v<PointerType>)
  {
    // Non-static member function.
    using Traits = km::traits::MemberFunctionPointerTraits<PointerType>;
    pFunctionInfo->traits =
      (info::FunctionInfo::ETrait::Const * Traits::kObjectIsConst);
    pFunctionInfo->returnType = queryCvrType<typename Traits::ReturnType>();
    rtti::detail::SystemPrivate::InitFormalArgumentsInfo(*pFunctionInfo, typename Traits::ArgumentTypes{});
    pFunctionInfo->fnInvoke = MakeNonStaticInvokeProxy<PFunction>(typename Traits::ArgumentTypes{}, std::make_index_sequence<Traits::ArgumentTypes::kSize>{});
  }
  else if constexpr (std::is_pointer_v<PointerType>)
  {
    // Static member function.
    // Note that there's no way to verify that the function is a static member function (e.g. it could be a global one).
    using Traits = km::traits::FunctionTraits<PointerType>;
    pFunctionInfo->traits = info::FunctionInfo::ETrait::Static;
    pFunctionInfo->returnType = queryCvrType<typename Traits::ReturnType>();
    rtti::detail::SystemPrivate::InitFormalArgumentsInfo(*pFunctionInfo, typename Traits::ArgumentTypes{});
    pFunctionInfo->fnInvoke = rtti::detail::SystemPrivate::MakeFunctionInvokeProxy<PFunction>(typename Traits::ArgumentTypes{}, std::make_index_sequence<Traits::ArgumentTypes::kSize>{});
  }
  else
  {
    static_assert(std::is_same_v<PointerType, PointerType>, "PFunction must be a (either static or non-static) member function pointer.");
  }

  return TypeInfoExtender::AddFunction(std::move(pFunctionInfo));
}

template<typename T>
template<typename ...TArgs, typename, typename>
FunctionInfoExtender NativeTypeInfoExtender<T>::AddConstructor(std::string_view t_name)
{
  using ArgumentsTypeList = traits::TypeList<TArgs...>;

  if (m_pInfo == nullptr)
  {
    return FunctionInfoExtender(nullptr);
  }

  auto pFunctionInfo = info::FunctionInfoPointer(std::in_place, queryType<T>());
  pFunctionInfo->name = t_name;
  pFunctionInfo->traits = info::FunctionInfo::ETrait::Static;
  pFunctionInfo->returnType = queryCvrType<T>();
  rtti::detail::SystemPrivate::InitFormalArgumentsInfo(*pFunctionInfo, ArgumentsTypeList{});
  pFunctionInfo->fnInvoke = MakeConstructorProxy(ArgumentsTypeList{}, std::make_index_sequence<ArgumentsTypeList::kSize>{});

  return TypeInfoExtender::AddFunction(std::move(pFunctionInfo));
}

template<typename T>
template<typename, typename>
bool NativeTypeInfoExtender<T>::GetEnumeratorsProperties(info::TypeInfo const& t_info, void* t_pOut, operations::EEnumProperty t_property, std::size_t t_index)
{
  auto const& enumInfo = static_cast<rtti::detail::SystemPrivate::NativeEnumTypeInfo<T> const&>(t_info);
  switch (t_property)
  {
  case operations::EEnumProperty::Count:
    *static_cast<std::size_t*>(t_pOut) = enumInfo.enumeratorsInfo.size();
    return true;

  case operations::EEnumProperty::Value:
    if (t_index >= enumInfo.enumeratorsInfo.size())
    {
      return false;
    }
    *static_cast<T*>(t_pOut) = std::get<0>(enumInfo.enumeratorsInfo[t_index]);
    return true;

  case operations::EEnumProperty::Name:
    if (t_index >= enumInfo.enumeratorsInfo.size())
    {
      return false;
    }
    *static_cast<std::string_view*>(t_pOut) = std::get<1>(enumInfo.enumeratorsInfo[t_index]);
    return true;

  default:
    return false;
  }
}

template<typename T>
template<typename TBaseType, typename, typename>
void const* NativeTypeInfoExtender<T>::TypeCast(info::TypeInfo const&, Type, bool t_castToBase, void const* t_pObject)
{
  static_assert(std::is_base_of_v<TBaseType, T>, "BaseType must be a base class of type T. Make sure T is a complete type.");

  if (t_castToBase)
  {
    return static_cast<TBaseType const*>(reinterpret_cast<T const*>(t_pObject));
  }
  else
  {
    return static_cast<T const*>(reinterpret_cast<TBaseType const*>(t_pObject));
  }
}

template<typename T>
template<auto PFunction, typename ...TArgs, std::size_t ...KIndexes>
operations::FunctionInvoke NativeTypeInfoExtender<T>::MakeNonStaticInvokeProxy(km::traits::TypeList<TArgs...>, std::index_sequence<KIndexes...>)
{
  using PointerType = decltype(PFunction);
  using Traits = km::traits::MemberFunctionPointerTraits<PointerType>;
  using ObjectType = std::remove_reference_t<typename Traits::ObjectCvrType>;
  using ReturnType = typename Traits::ReturnType;
  static_assert(std::is_same_v<km::traits::TypeList<TArgs...>, typename Traits::ArgumentTypes>);

  return [](info::FunctionInfo const&, void* t_pReturnValue, void* t_pThis, Span<void* const> t_arguments) -> void const*
  {
    if constexpr (std::is_void_v<ReturnType>)
    {
      // The function has no return value; return nullptr.
      if constexpr (Traits::kObjectIsRValueReference)
      {
        (std::move(static_cast<ObjectType*>(t_pThis)).*PFunction)(std::forward<TArgs>(*static_cast<std::remove_reference_t<TArgs>*>(t_arguments[KIndexes]))...);
      }
      else
      {
        ((*static_cast<ObjectType*>(t_pThis)).*PFunction)(std::forward<TArgs>(*static_cast<std::remove_reference_t<TArgs>*>(t_arguments[KIndexes]))...);
      }
      return nullptr;
    }
    else if constexpr (std::is_lvalue_reference_v<ReturnType>)
    {
      // Return a pointer to the referenced object.
      if constexpr (Traits::kObjectIsRValueReference)
      {
        return &((std::move(static_cast<ObjectType*>(t_pThis)).*PFunction)(std::forward<TArgs>(*static_cast<std::remove_reference_t<TArgs>*>(t_arguments[KIndexes]))...));
      }
      else
      {
        return &(((*static_cast<ObjectType*>(t_pThis)).*PFunction)(std::forward<TArgs>(*static_cast<std::remove_reference_t<TArgs>*>(t_arguments[KIndexes]))...));
      }
    }
    else
    {
      // Perform in-place construction of the return value on t_pReturnValue.
      if constexpr (Traits::kObjectIsRValueReference)
      {
        return ::new (t_pReturnValue) ReturnType((std::move(static_cast<ObjectType*>(t_pThis)).*PFunction)(std::forward<TArgs>(*static_cast<std::remove_reference_t<TArgs>*>(t_arguments[KIndexes]))...));
      }
      else
      {
        return ::new (t_pReturnValue) ReturnType(((*static_cast<ObjectType*>(t_pThis)).*PFunction)(std::forward<TArgs>(*static_cast<std::remove_reference_t<TArgs>*>(t_arguments[KIndexes]))...));
      }
    }
  };
}

template<typename T>
template<typename ...TArgs, std::size_t ...KIndexes>
operations::FunctionInvoke NativeTypeInfoExtender<T>::MakeConstructorProxy(km::traits::TypeList<TArgs...>, std::index_sequence<KIndexes...>)
{
  return [](info::FunctionInfo const&, void* t_pReturnValue, void* t_pThis, Span<void* const> t_arguments) -> void const*
  {
    // Perform in-place construction of the new value on t_pReturnValue.
    return ::new (t_pReturnValue) T(std::forward<TArgs>(*static_cast<std::remove_reference_t<TArgs>*>(t_arguments[KIndexes]))...);
  };
}
}
