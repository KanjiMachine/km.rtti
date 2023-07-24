//!
//! @file   km/rtti/info/data.h
//! @author KanjiMachine
//! @brief  Data that can be attached to info objects.
//!

#pragma once

#include "../object.h"

namespace km::rtti
{
class formal_argument;
class function;
class type;
class variable;
}

namespace km::rtti::extenders
{
class info_extender;
}

namespace km::rtti::info
{

//! @brief Signature of a handler invoked when data is added to/removed from a type/variable/function/formal argument.
//! @param t_identifier Identifier of the type/variable/function/formal argument where the data was added/removed.
//! @param t_data The data that was added/removed.
//! @param t_added If true, then the data was added; if false, then the data was removed.
//! @return true if the data can be attached to the type/variable/function/formal argument; false otherwise; on removal it's irrelevant.
template<typename Identifier>
using data_handler_callback_t = bool(*)(Identifier t_identifier, object const& t_data, bool t_added);

//! @brief Handler for data addition and removal from types/variables/functions/formal arguments.
//! A data handler can be used to do additional work when data is attached to a type/variable/function/formal argument (e.g. to mantain some custom mapping with the attached data).
struct data_handler
{
	data_handler_callback_t<type> type_handler;
	data_handler_callback_t<variable> variable_handler;
	data_handler_callback_t<function> function_handler;
	data_handler_callback_t<formal_argument> formal_argument_handler;
};

//! @brief Data that can be attached to an info object.
struct data
{
	//! @brief The data's value.
	object value;

	//! @brief Data handler that will receive attach and removal events for this data.
	data_handler const* handler = nullptr;

	//! @brief The extender that owns this data.
	extenders::info_extender const* owner = nullptr;
};

}
