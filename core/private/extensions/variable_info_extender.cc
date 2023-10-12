//!
//! @file   extensions/variable_info_extender.cc
//! @author KanjiMachine
//! @brief  Extender for variables.
//!

#include "extensions/variable_info_extender.h"

#include "info/variable_info.h"

namespace km::rtti::extensions
{

variable_info_extender::variable_info_extender() :
	info_extender{}
{
}

variable_info_extender::variable_info_extender(token const* t_token, info::variable_info* t_info) :
	info_extender{ t_token, t_info }
{
}

variable_info_extender::~variable_info_extender()
{
}

}
