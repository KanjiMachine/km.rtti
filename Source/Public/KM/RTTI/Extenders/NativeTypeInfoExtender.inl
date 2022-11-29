//!
//! @file   KM/RTTI/Extenders/NativeTypeInfoExtender.inl
//! @author KanjiMachine
//! @brief  Extender for native C++ types.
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
namespace detail_extenders
{
template<typename T>
struct ExternalMemberFunctionTraits
{
  static constexpr bool kIsValid = false;
};

template<typename TObject, typename TReturnType, typename ...TArgs>
struct ExternalMemberFunctionTraits<TReturnType(*)(TObject&, TArgs...)>
{
  static constexpr bool kIsValid = true;

  using ObjectType = std::remove_cv_t<TObject>;
  using ObjectCvrType = std::add_lvalue_reference_t<TObject>;
  using ReturnType = TReturnType;
  using ArgumentTypes = traits::TypeList<TArgs...>;
  using FunctionType = TReturnType(TArgs...);
  static constexpr bool kObjectIsConst = std::is_const_v<TObject>;
  static constexpr bool kObjectIsVolatile = std::is_volatile_v<TObject>;
  static constexpr bool kObjectIsReference = true;
  static constexpr bool kObjectIsRValueReference = false;
};

template<typename TObject, typename TReturnType, typename ...TArgs>
struct ExternalMemberFunctionTraits<TReturnType(*)(TObject&&, TArgs...)>
{
  static constexpr bool kIsValid = true;

  using ObjectType = std::remove_cv_t<TObject>;
  using ObjectCvrType = std::add_rvalue_reference_t<TObject>;
  using ReturnType = TReturnType;
  using ArgumentTypes = traits::TypeList<TArgs...>;
  using FunctionType = TReturnType(TArgs...);
  static constexpr bool kObjectIsConst = std::is_const_v<TObject>;
  static constexpr bool kObjectIsVolatile = std::is_volatile_v<TObject>;
  static constexpr bool kObjectIsReference = true;
  static constexpr bool kObjectIsRValueReference = true;
};

template<typename TFunctionPointer>
constexpr bool kCanBeExternalMemberFunction = ExternalMemberFunctionTraits<TFunctionPointer>::kIsValid;

//! @brief Helper that provides the correct function traits class for the given function pointer type.
//! It works with non-static member functions (only for class types) and external member functions (static member/global functions
//! with an explicit 'this' parameter as first argument).
template<typename TFunctionPointer>
using NonStaticMemberFunctionTraits = std::conditional_t<
  std::is_member_function_pointer_v<TFunctionPointer>,
  traits::MemberFunctionPointerTraits<TFunctionPointer>,
  std::conditional_t<
    kCanBeExternalMemberFunction<TFunctionPointer>,
    ExternalMemberFunctionTraits<TFunctionPointer>,
    void
  >
>;
}

template<typename T>
NativeTypeInfoExtender<T>::NativeTypeInfoExtender() :
  TypeInfoExtender(GetNativeInfo())
{
}

template<typename T>
NativeTypeInfoExtender<T>::~NativeTypeInfoExtender()
{
}

template<typename T>
template<typename, typename>
bool NativeTypeInfoExtender<T>::AddEnumerators(Span<std::tuple<T, std::string_view> const> t_enumerators)
{
  auto const pInfo = static_cast<detail_rtti::SystemPrivate::NativeEnumerationTypeInfo<T>*>(GetInfo());
  if (pInfo == nullptr)
  {
    return false;
  }

  return pInfo->AddEnumerators(t_enumerators);
}

template<typename T>
template<typename ...TBaseTypes, typename, typename>
bool NativeTypeInfoExtender<T>::SetBaseClasses()
{
  static_assert((std::is_base_of_v<TBaseTypes, T> && ...), "TBaseTypes must be base classes of type T. Make sure T is a complete type.");
  const std::array<info::BaseClassInfo, sizeof...(TBaseTypes)> baseTypes{ info::BaseClassInfo{ queryType<TBaseTypes>(), &TypeCast<TBaseTypes> }... };
  return TypeInfoExtender::SetBaseClasses(ToSpan(baseTypes));
}

template<typename T>
template<auto PVariable, typename, typename>
VariableInfoExtender NativeTypeInfoExtender<T>::AddVariable(std::string_view t_name)
{
  return VariableInfoExtender{ AddVariableInfo<PVariable>(t_name), GetOwner() };
}

template<typename T>
template<auto PFunction, typename, typename>
FunctionInfoExtender NativeTypeInfoExtender<T>::AddFunction(std::string_view t_name)
{
  return FunctionInfoExtender{ AddFunctionInfo<PFunction>(t_name), GetOwner() };
}

template<typename T>
template<auto PFunction, typename, typename>
FunctionInfoExtender NativeTypeInfoExtender<T>::AddStaticFunction(std::string_view t_name)
{
  return FunctionInfoExtender{ AddStaticFunctionInfo<PFunction>(t_name), GetOwner() };
}

template<typename T>
template<typename ...TArgs, typename, typename>
FunctionInfoExtender NativeTypeInfoExtender<T>::AddConstructor(std::string_view t_name)
{
  return FunctionInfoExtender{ AddConstructorInfo<TArgs...>(t_name), GetOwner() };
}

template<typename T>
template<auto PVariable, typename, typename>
VariableInfoExtender NativeTypeInfoExtender<T>::GetVariable()
{
  static_assert(PVariable != nullptr, "Pointer to member variable must be non-null.");
  using PointerType = decltype(PVariable);

  info::VariableInfo* pVariableInfo = nullptr;
  info::TypeInfo* const pInfo = GetInfo();
  if (pInfo)
  {
    operations::VariableAccess fnProxy = nullptr;
    if constexpr (std::is_member_object_pointer_v<PointerType>)
    {
      fnProxy = MakeNonStaticAccessProxy<PVariable>();
    }
    else if constexpr (std::is_pointer_v<PointerType>)
    {
      fnProxy = &detail_rtti::SystemPrivate::VariableAccessProxy<PVariable>;
    }
    else
    {
      static_assert(std::is_same_v<PointerType, PointerType>, "PVariable must be a (either static or non-static) member object pointer.");
    }
    auto const it = std::find_if(
      pInfo->GetVariables().begin(),
      pInfo->GetVariables().end(),
      [fnProxy](info::TypeInfo::VariableData const& t_data) { t_data.data->GetAccessProxy() == fnProxy; });
    if (it != pInfo->GetVariables().end())
    {
      pVariableInfo = it->data.get();
    }
  }

  return VariableInfoExtender{ pVariableInfo, GetOwner() };
}

template<typename T>
template<auto PFunction, typename, typename>
FunctionInfoExtender NativeTypeInfoExtender<T>::GetFunction()
{
  static_assert(PFunction != nullptr, "Pointer to member function must be non-null.");
  using PointerType = decltype(PFunction);

  using Traits = detail_extenders::NonStaticMemberFunctionTraits<PointerType>;
  static_assert(!std::is_void_v<Traits>, "PFunction must be a pointer to either non-static member function, or static member/global function with 'this' as first argument.");

  // The object type must match.
  static_assert(std::is_same_v<typename Traits::ObjectType, T>, "PFunction is not a non-static member function of this type.");

  info::FunctionInfo* pFunctionInfo = nullptr;
  info::TypeInfo* const pInfo = GetInfo();
  if (pInfo)
  {
    operations::FunctionInvoke const fnProxy = MakeNonStaticInvokeProxy<PFunction>(typename Traits::ArgumentTypes{}, std::make_index_sequence<Traits::ArgumentTypes::kSize>{});
    auto const it = std::find_if(
      pInfo->GetFunctions().begin(),
      pInfo->GetFunctions().end(),
      [fnProxy](info::TypeInfo::FunctionData const& t_data) { t_data.data->GetInvokeProxy() == fnProxy; });
    if (it != pInfo->GetFunctions().end())
    {
      pFunctionInfo = it->data.get();
    }
  }

  return FunctionInfoExtender{ pFunctionInfo, GetOwner() };
}

template<typename T>
template<auto PFunction, typename, typename>
FunctionInfoExtender NativeTypeInfoExtender<T>::GetStaticFunction()
{
  static_assert(PFunction != nullptr, "Pointer to member function must be non-null.");

  using PointerType = decltype(PFunction);
  static_assert(std::is_pointer_v<PointerType>, "PFunction must be a pointer to either a static member function or a global function.");

  using Traits = km::traits::FunctionTraits<PointerType>;

  info::FunctionInfo* pFunctionInfo = nullptr;
  info::TypeInfo* const pInfo = GetInfo();
  if (pInfo)
  {
    operations::FunctionInvoke const fnProxy = detail_rtti::SystemPrivate::MakeFunctionInvokeProxy<PFunction>(typename Traits::ArgumentTypes{}, std::make_index_sequence<Traits::ArgumentTypes::kSize>{});
    auto const it = std::find_if(
      pInfo->GetFunctions().begin(),
      pInfo->GetFunctions().end(),
      [fnProxy](info::TypeInfo::FunctionData const& t_data) { t_data.data->GetInvokeProxy() == fnProxy; });
    if (it != pInfo->GetFunctions().end())
    {
      pFunctionInfo = it->data.get();
    }
  }

  return FunctionInfoExtender{ pFunctionInfo, GetOwner() };
}

template<typename T>
template<typename ...TArgs, typename, typename>
FunctionInfoExtender NativeTypeInfoExtender<T>::GetConstructor()
{
  using ArgumentsTypeList = traits::TypeList<TArgs...>;

  info::FunctionInfo* pFunctionInfo = nullptr;
  info::TypeInfo* const pInfo = GetInfo();
  if (pInfo)
  {
    operations::FunctionInvoke const fnProxy = MakeConstructorProxy(ArgumentsTypeList{}, std::make_index_sequence<ArgumentsTypeList::kSize>{});
    auto const it = std::find_if(
      pInfo->GetFunctions().begin(),
      pInfo->GetFunctions().end(),
      [fnProxy](info::TypeInfo::FunctionData const& t_data) { t_data.data->GetInvokeProxy() == fnProxy; });
    if (it != pInfo->GetFunctions().end())
    {
      pFunctionInfo = it->data.get();
    }
  }

  return FunctionInfoExtender{ pFunctionInfo, GetOwner() };
}

template<typename T>
void NativeTypeInfoExtender<T>::Refresh()
{
  RefreshInfo(GetNativeInfo());
}

template<typename T>
info::TypeInfo* NativeTypeInfoExtender<T>::GetNativeInfo()
{
  return detail_rtti::SystemPrivate::GetTypeInfo<T>();
}

template<typename T>
template<typename TBaseType, typename, typename>
void const volatile* NativeTypeInfoExtender<T>::TypeCast(info::TypeInfo const&, Type, bool t_castToBase, void const volatile* t_pObject)
{
  static_assert(std::is_base_of_v<TBaseType, T>, "BaseType must be a base class of type T. Make sure T is a complete type.");

  if (t_castToBase)
  {
    return static_cast<TBaseType const volatile*>(reinterpret_cast<T const volatile*>(t_pObject));
  }
  else
  {
    return static_cast<T const volatile*>(reinterpret_cast<TBaseType const volatile*>(t_pObject));
  }
}

template<typename T>
template<auto PVariable, typename, typename>
operations::VariableAccess NativeTypeInfoExtender<T>::MakeNonStaticAccessProxy()
{
  return
    [](info::VariableInfo const&, void const volatile* t_pObject) -> void const volatile*
    {
      return std::addressof(static_cast<T const volatile*>(t_pObject)->*PVariable);
    };
}

template<typename T>
template<auto PFunction, typename ...TArgs, std::size_t ...KIndexes>
operations::FunctionInvoke NativeTypeInfoExtender<T>::MakeNonStaticInvokeProxy(km::traits::TypeList<TArgs...>, std::index_sequence<KIndexes...>)
{
  using PointerType = decltype(PFunction);
  using Traits = detail_extenders::NonStaticMemberFunctionTraits<PointerType>;
  static_assert(!std::is_void_v<Traits>, "PFunction must be a pointer to either non-static member function, or static member/global function with 'this' as first argument.");

  // ObjectCvrType is forced to lvalue if it's not a reference type.
  using ObjectCvrType = std::conditional_t<
    Traits::kObjectIsReference,
    typename Traits::ObjectCvrType,
    std::add_lvalue_reference_t<typename Traits::ObjectCvrType>
  >;
  using ObjectCvType = std::remove_reference_t<ObjectCvrType>;
  using ReturnType = typename Traits::ReturnType;
  static_assert(std::is_same_v<km::traits::TypeList<TArgs...>, typename Traits::ArgumentTypes>);

  constexpr bool isMemberFunction = std::is_member_function_pointer_v<PointerType>;

  return [](info::FunctionInfo const&, void* t_pReturnValue, void* t_pThis, Span<void* const> t_arguments) -> void const volatile*
  {
    if constexpr (std::is_void_v<ReturnType>)
    {
      // The function has no return value; return nullptr.
      if constexpr (isMemberFunction)
      {
        (static_cast<ObjectCvrType>(*static_cast<ObjectCvType*>(t_pThis)).*PFunction)(std::forward<TArgs>(*static_cast<std::remove_reference_t<TArgs>*>(t_arguments[KIndexes]))...);
      }
      else
      {
        (*PFunction)(static_cast<ObjectCvrType>(*static_cast<ObjectCvType*>(t_pThis)), std::forward<TArgs>(*static_cast<std::remove_reference_t<TArgs>*>(t_arguments[KIndexes]))...);
      }
      return nullptr;
    }
    else if constexpr (std::is_lvalue_reference_v<ReturnType>)
    {
      // Return a pointer to the referenced object.
      if constexpr (isMemberFunction)
      {
        return &((static_cast<ObjectCvrType>(*static_cast<ObjectCvType*>(t_pThis)).*PFunction)(std::forward<TArgs>(*static_cast<std::remove_reference_t<TArgs>*>(t_arguments[KIndexes]))...));
      }
      else
      {
        return &((*PFunction)(static_cast<ObjectCvrType>(*static_cast<ObjectCvType*>(t_pThis)), std::forward<TArgs>(*static_cast<std::remove_reference_t<TArgs>*>(t_arguments[KIndexes]))...));
      }
    }
    else
    {
      // Perform in-place construction of the return value on t_pReturnValue.
      if constexpr (isMemberFunction)
      {
        return ::new (t_pReturnValue) ReturnType((static_cast<ObjectCvrType>(*static_cast<ObjectCvType*>(t_pThis)).*PFunction)(std::forward<TArgs>(*static_cast<std::remove_reference_t<TArgs>*>(t_arguments[KIndexes]))...));
      }
      else
      {
        return ::new (t_pReturnValue) ReturnType((*PFunction)(static_cast<ObjectCvrType>(*static_cast<ObjectCvType*>(t_pThis)), std::forward<TArgs>(*static_cast<std::remove_reference_t<TArgs>*>(t_arguments[KIndexes]))...));
      }
    }
  };
}

template<typename T>
template<typename ...TArgs, std::size_t ...KIndexes>
operations::FunctionInvoke NativeTypeInfoExtender<T>::MakeConstructorProxy(km::traits::TypeList<TArgs...>, std::index_sequence<KIndexes...>)
{
  return [](info::FunctionInfo const&, void* t_pReturnValue, void* t_pThis, Span<void* const> t_arguments) -> void const volatile*
  {
    // Perform in-place construction of the new value on t_pReturnValue.
    return ::new (t_pReturnValue) T(std::forward<TArgs>(*static_cast<std::remove_reference_t<TArgs>*>(t_arguments[KIndexes]))...);
  };
}

template<typename T>
template<auto PVariable, typename, typename>
info::VariableInfo* NativeTypeInfoExtender<T>::AddVariableInfo(std::string_view t_name)
{
  if (GetInfo() == nullptr)
  {
    return nullptr;
  }

  static_assert(PVariable != nullptr, "Pointer to member variable must be non-null.");
  using PointerType = decltype(PVariable);

  auto pVariableInfo = std::make_unique<info::VariableInfo>(queryType<T>());
  pVariableInfo->SetName(t_name);
  if constexpr (std::is_member_object_pointer_v<PointerType>)
  {
    // Non-static member variable.
    pVariableInfo->SetTraits(info::EVariableTrait::None);
    pVariableInfo->SetType(queryCvrType<typename km::traits::MemberObjectPointerTraits<PointerType>::Type>());
    pVariableInfo->SetAccessProxy(MakeNonStaticAccessProxy<PVariable>());
  }
  else if constexpr (std::is_pointer_v<PointerType>)
  {
    // Static member variable.
    // Note that there's no way to verify that the variable is a static member variable (e.g. it could be a global one).
    pVariableInfo->SetTraits(info::EVariableTrait::Static);
    pVariableInfo->SetType(queryCvrType<std::remove_pointer_t<PointerType>>());
    pVariableInfo->SetAccessProxy(&detail_rtti::SystemPrivate::VariableAccessProxy<PVariable>);
  }
  else
  {
    static_assert(std::is_same_v<PointerType, PointerType>, "PVariable must be a (either static or non-static) member object pointer.");
  }

  return TypeInfoExtender::AddVariableInfo(std::move(pVariableInfo));
}

template<typename T>
template<auto PFunction, typename, typename>
info::FunctionInfo* NativeTypeInfoExtender<T>::AddFunctionInfo(std::string_view t_name)
{
  static_assert(PFunction != nullptr, "Pointer to member function must be non-null.");
  using PointerType = decltype(PFunction);

  using Traits = detail_extenders::NonStaticMemberFunctionTraits<PointerType>;
  static_assert(!std::is_void_v<Traits>, "PFunction must be a pointer to either non-static member function, or static member/global function with 'this' as first argument.");

  // The object type must match.
  static_assert(std::is_same_v<typename Traits::ObjectType, T>, "PFunction is not a non-static member function of this type.");

  if (GetInfo() == nullptr)
  {
    return nullptr;
  }

  auto pFunctionInfo = std::make_unique<info::FunctionInfo>(queryType<T>());
  pFunctionInfo->SetName(t_name);
  pFunctionInfo->SetTraits(
    (info::EFunctionTrait::Const    * Traits::kObjectIsConst) |
    (info::EFunctionTrait::Volatile * Traits::kObjectIsVolatile));
  pFunctionInfo->SetReturnType(queryCvrType<typename Traits::ReturnType>());
  detail_rtti::SystemPrivate::InitFormalArgumentsInfo(*pFunctionInfo, typename Traits::ArgumentTypes{});
  pFunctionInfo->SetInvokeProxy(MakeNonStaticInvokeProxy<PFunction>(typename Traits::ArgumentTypes{}, std::make_index_sequence<Traits::ArgumentTypes::kSize>{}));

  return TypeInfoExtender::AddFunctionInfo(std::move(pFunctionInfo));
}

template<typename T>
template<auto PFunction, typename, typename>
info::FunctionInfo* NativeTypeInfoExtender<T>::AddStaticFunctionInfo(std::string_view t_name)
{
  static_assert(PFunction != nullptr, "Pointer to member function must be non-null.");

  using PointerType = decltype(PFunction);
  static_assert(std::is_pointer_v<PointerType>, "PFunction must be a pointer to either a static member function or a global function.");

  using Traits = km::traits::FunctionTraits<PointerType>;

  if (GetInfo() == nullptr)
  {
    return nullptr;
  }

  auto pFunctionInfo = std::make_unique<info::FunctionInfo>(queryType<T>());
  pFunctionInfo->SetName(t_name);
  pFunctionInfo->SetTraits(info::EFunctionTrait::Static);
  pFunctionInfo->SetReturnType(queryCvrType<typename Traits::ReturnType>());
  detail_rtti::SystemPrivate::InitFormalArgumentsInfo(*pFunctionInfo, typename Traits::ArgumentTypes{});
  pFunctionInfo->SetInvokeProxy(detail_rtti::SystemPrivate::MakeFunctionInvokeProxy<PFunction>(typename Traits::ArgumentTypes{}, std::make_index_sequence<Traits::ArgumentTypes::kSize>{}));

  return TypeInfoExtender::AddFunctionInfo(std::move(pFunctionInfo));
}

template<typename T>
template<typename ...TArgs, typename, typename>
info::FunctionInfo* NativeTypeInfoExtender<T>::AddConstructorInfo(std::string_view t_name)
{
  using ArgumentsTypeList = traits::TypeList<TArgs...>;

  if (GetInfo() == nullptr)
  {
    return nullptr;
  }

  auto pFunctionInfo = std::make_unique<info::FunctionInfo>(queryType<T>());
  pFunctionInfo->SetName(t_name);
  // Constructors are static functions.
  pFunctionInfo->SetTraits(info::EFunctionTrait::Static);
  pFunctionInfo->SetReturnType(queryCvrType<T>());
  detail_rtti::SystemPrivate::InitFormalArgumentsInfo(*pFunctionInfo, ArgumentsTypeList{});
  pFunctionInfo->SetInvokeProxy(MakeConstructorProxy(ArgumentsTypeList{}, std::make_index_sequence<ArgumentsTypeList::kSize>{}));

  return TypeInfoExtender::AddFunctionInfo(std::move(pFunctionInfo));
}
}
