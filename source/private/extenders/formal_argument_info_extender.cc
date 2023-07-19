//!
//! @file   extenders/formal_argument_info_extender.cc
//! @author KanjiMachine
//! @brief  Extender for formal arguments.
//!

#include "extenders/formal_argument_info_extender.h"

#include "info/formal_argument_info.h"

namespace km::rtti::extenders
{

formal_argument_info_extender::formal_argument_info_extender(info::formal_argument_info* t_info, info_extender const* t_owner) :
	info_extender{ t_info, t_owner }
{
}

formal_argument_info_extender::~formal_argument_info_extender()
{
}

bool formal_argument_info_extender::set_name(std::string_view t_name)
{
	info::formal_argument_info* const info = get_info();
	if (info == nullptr)
	{
		return false;
	}

	return info->set_name(t_name);
}

bool formal_argument_info_extender::set_default_value(object&& t_default_value)
{
	info::formal_argument_info* const info = get_info();
	if (info == nullptr)
	{
		return false;
	}

	return info->set_default_value(std::move(t_default_value), get_owner());
}

}
