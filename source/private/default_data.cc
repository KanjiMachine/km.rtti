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
bool PersistentId::DataHandler(Type t_type, Uuid const& t_data, bool t_isAdded)
{
	// @todo Update the Persistent ID => Type map.
	return true;
}

bool PersistentId::DataHandler(Variable t_variable, Uuid const& t_data, bool t_isAdded)
{
	// @todo Update the Persistent ID => Variable map.
	return true;
}

bool PersistentId::DataHandler(Function t_function, Uuid const& t_data, bool t_isAdded)
{
	// @todo Update the Persistent ID => Function map.
	return true;
}

bool PersistentId::DataHandler(FormalArgument t_formalArgument, Uuid const& t_data, bool t_isAdded)
{
	// PersistentId on formal arguments is not supported.
	return false;
}
}
