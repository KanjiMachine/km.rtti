//!
//! @file   default_data.cc
//! @author KanjiMachine
//! @brief  Collection of predefined and commonly used custom data definitions.
//!

#include "default_data.h"

#include "formal_argument.h"
#include "function.h"
#include "type.h"
#include "variable.h"

namespace km::rtti::default_data
{

bool persistent_id::data_handler(type t_type, uuid const& t_data, bool t_added)
{
	// @todo Update the Persistent ID => type map.
	return true;
}

bool persistent_id::data_handler(variable t_variable, uuid const& t_data, bool t_added)
{
	// @todo Update the Persistent ID => variable map.
	return true;
}

bool persistent_id::data_handler(function t_function, uuid const& t_data, bool t_added)
{
	// @todo Update the Persistent ID => function map.
	return true;
}

bool persistent_id::data_handler(formal_argument t_formal_argument, uuid const& t_data, bool t_added)
{
	// persistent_id on formal arguments is not supported.
	return false;
}

}
