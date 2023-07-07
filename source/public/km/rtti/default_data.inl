//!
//! @file   km/rtti/default_data.inl
//! @author KanjiMachine
//! @brief  Collection of predefined and commonly used custom data definitions.
//!

#pragma once

#include "default_data.h"

#include "formal_argument.h"
#include "function.h"
#include "object.h"
#include "system.h"
#include "type.h"
#include "variable.h"
#include "info/data.h"

namespace km::rtti::default_data
{
namespace detail_Template
{
template<typename TDataClass, typename TIdentifier, typename = void>
struct HasDataHandler : std::false_type {};

template<typename TDataClass, typename TIdentifier>
struct HasDataHandler<TDataClass, TIdentifier, std::enable_if_t<std::is_same_v<bool, decltype(TDataClass::DataHandler(std::declval<TIdentifier>(), std::declval<typename TDataClass::DataType const&>(), std::declval<bool>()))>>> : std::true_type {};

template<typename TDataClass, typename TIdentifier>
constexpr bool kHasDataHandler = HasDataHandler<TDataClass, TIdentifier>::value;

template<typename TDataClass, typename TIdentifier>
bool DataHandler(TIdentifier t_identifier, Object const& t_data, bool t_isAdded)
{
	using DataType = typename TDataClass::DataType;

	// DataHandler() might be executed in the context of an info cleanup handler, so we can't use queryType<>() and, by extension, Object::Cast<>().
	// We must make the assumption that the data has the correct type.
	DataType const* const pData = static_cast<DataType*>(t_data.Cast(t_data.GetType()));
	if (pData)
	{
		return TDataClass::DataHandler(t_identifier, *pData, t_isAdded);
	}

	return true;
}

template<typename TDataClass, typename TIdentifier>
constexpr info::DataHandler::Callback<TIdentifier> GetDataHandler()
{
	if constexpr (kHasDataHandler<TDataClass, TIdentifier>)
	{
		return &DataHandler<TDataClass, TIdentifier>;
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
	detail_Template::GetDataHandler<TDataClass, Function>(),
	detail_Template::GetDataHandler<TDataClass, FormalArgument>()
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
