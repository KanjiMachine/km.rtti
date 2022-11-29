//!
//! @file   KM/RTTI/Info/Data.h
//! @author KanjiMachine
//! @brief  Data that can be attached to info objects.
//!

#pragma once

#include "../Object.h"

namespace km::rtti
{
class Function;
class Type;
class Variable;
}

namespace km::rtti::extenders
{
class InfoExtender;
}

namespace km::rtti::info
{
//! @brief Handler for data addition and removal from types/variables/functions.
//! A data handler can be used to do additional work when data is attached to a type/variable/function (e.g. to mantain a map between data and types/variables/functions).
struct DataHandler
{
	//! @brief Signature of a handler invoked when data is added to/removed from a type/variable/function.
	//! @param t_identifier Identifier of the type/variable/function where the data was added/removed.
	//! @param t_data The data that was added/removed.
	//! @param t_isAdded If true, then the data was added; if false, then the data was removed.
	//! @return true if the data can be attached to the type/variable/function; false otherwise; on removal it's irrelevant.
	template<typename TIdentifier>
	using Callback = bool(*)(TIdentifier t_identifier, Object const& t_data, bool t_isAdded);

	Callback<Type>     fnHandlerType;
	Callback<Variable> fnHandlerVariable;
	Callback<Function> fnHandlerFunction;
};

//! @brief Data that can be attached to an info object.
struct Data
{
	//! @brief The data's value.
	Object value;
	//! @brief Data handler that will receive attach and removal events for this data.
	DataHandler const* pHandler = nullptr;
	//! @brief The extender that owns this data.
	extenders::InfoExtender const* pOwner = nullptr;
};
}
