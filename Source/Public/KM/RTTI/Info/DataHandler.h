//!
//! @file   KM/RTTI/Info/DataHandler.h
//! @author KanjiMachine
//! @brief  .
//!

#pragma once

namespace km::rtti
{
class Function;
class Object;
class Type;
class Variable;
}

namespace km::rtti::info
{
struct DataHandler
{
	template<typename TReference>
	using Callback = bool(TReference, Object const& t_data, bool t_isAdded);

	Callback<Type>*     fnHandlerType;
	Callback<Variable>* fnHandlerVariable;
	Callback<Function>* fnHandlerFunction;
};
}
