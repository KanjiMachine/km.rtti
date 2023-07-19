//!
//! @file   extenders/variable_info_extender.cc
//! @author KanjiMachine
//! @brief  Extender for variables.
//!

#include "extenders/variable_info_extender.h"

#include "info/variable_info.h"

namespace km::rtti::extenders
{

variable_info_extender::variable_info_extender(info::variable_info* t_info, info_extender const* t_owner) :
	info_extender{ t_info, t_owner }
{
}

variable_info_extender::~variable_info_extender()
{
}

}
