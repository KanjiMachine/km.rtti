//!
//! @file   km/rtti/info/data.h
//! @author KanjiMachine
//! @brief  Data that can be attached to info objects.
//!

#pragma once

#include "../object.h"

namespace km::rtti
{
class FormalArgument;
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
//! @brief Handler for data addition and removal from types/variables/functions/formal arguments.
//! A data handler can be used to do additional work when data is attached to a type/variable/function/formal argument (e.g. to mantain some custom mapping with the attached data).
struct DataHandler
{
	//! @brief Signature of a handler invoked when data is added to/removed from a type/variable/function/formal argument.
	//! @param t_identifier Identifier of the type/variable/function/formal argument where the data was added/removed.
	//! @param t_data The data that was added/removed.
	//! @param t_isAdded If true, then the data was added; if false, then the data was removed.
	//! @return true if the data can be attached to the type/variable/function/formal argument; false otherwise; on removal it's irrelevant.
	template<typename TIdentifier>
	using Callback = bool(*)(TIdentifier t_identifier, Object const& t_data, bool t_isAdded);

	Callback<Type>           fnHandlerType;
	Callback<Variable>       fnHandlerVariable;
	Callback<Function>       fnHandlerFunction;
	Callback<FormalArgument> fnHandlerFormalArgument;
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
