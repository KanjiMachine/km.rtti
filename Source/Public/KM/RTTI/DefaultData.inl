//!
//! @file   KM/RTTI/DefaultData.inl
//! @author KanjiMachine
//! @brief  Collection of predefined and commonly used custom data definitions.
//!

#pragma once

#include "DefaultData.h"

#include "Object.h"
#include "System.h"
#include "Type.h"

namespace km::rtti::default_data
{
namespace detail_Template
{
template<typename TDataClass, typename TReference, typename = void>
struct HasDataHandler : std::false_type {};

template<typename TDataClass, typename TReference>
struct HasDataHandler<TDataClass, TReference, std::enable_if_t<std::is_same_v<bool, decltype(TDataClass::DataHandler(std::declval<TReference>(), std::declval<typename TDataClass::DataType const&>(), std::declval<bool>()))>>> : std::true_type {};

template<typename TDataClass, typename TReference>
constexpr bool kHasDataHandler = HasDataHandler<TDataClass, TReference>::value;

template<typename TDataClass, typename TReference>
bool DataHandler(TReference t_reference, Object const& t_data, bool t_isAdded)
{
  using DataType = typename TDataClass::DataType;

  DataType const* const pData = t_data.Cast<DataType const>();
  if (pData)
  {
    return TDataClass::DataHandler(t_reference, *pData, t_isAdded);
  }

  return true;
}

template<typename TDataClass, typename TReference>
info::DataHandler::Callback<TReference>* GetDataHandler()
{
  if constexpr (kHasDataHandler<TDataClass, TReference>)
  {
    return &DataHandler<TDataClass, TReference>;
  }
  else
  {
    return nullptr;
  }
}
}

template<typename TDataClass>
info::DataHandler const Template<TDataClass>::kHandler{
  detail_Template::GetDataHandler<TDataClass, Type>(),
  detail_Template::GetDataHandler<TDataClass, Variable>(),
  detail_Template::GetDataHandler<TDataClass, Function>()
};

template<typename TDataClass>
template<typename TReference>
auto Template<TDataClass>::Get(TReference t_reference)
{
  using ViewType = typename TDataClass::ViewType;
  using DataType = typename TDataClass::DataType;

  DataType const* const pData = t_reference.GetData(TDataClass::kDataUuid).template Cast<DataType const>();
  if (pData)
  {
    return ViewType{ *pData };
  }

  return ViewType{};
}
}
