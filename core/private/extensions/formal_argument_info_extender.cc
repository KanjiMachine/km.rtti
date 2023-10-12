//!
//! @file   extensions/formal_argument_info_extender.cc
//! @author KanjiMachine
//! @brief  Extender for formal arguments.
//!

#include "extensions/formal_argument_info_extender.h"

#include "info/formal_argument_info.h"

namespace km::rtti::extensions
{

formal_argument_info_extender::formal_argument_info_extender() :
	info_extender{}
{
}

formal_argument_info_extender::formal_argument_info_extender(token const* t_token, info::formal_argument_info* t_info) :
	info_extender{ t_token, t_info }
{
}

formal_argument_info_extender::formal_argument_info_extender(formal_argument_info_extender const&) = default;

formal_argument_info_extender::formal_argument_info_extender(formal_argument_info_extender&& t_other) noexcept :
	info_extender{ std::move(t_other) }
{
}

formal_argument_info_extender::~formal_argument_info_extender()
{
}

bool formal_argument_info_extender::set_name(std::string_view t_name)
{
	if (is_valid())
	{
		return get_info().set_name(t_name);
	}
	return false;
}

bool formal_argument_info_extender::set_default_value(object&& t_default_value)
{
	if (is_valid())
	{
		return get_info().set_default_value(std::move(t_default_value), get_token());
	}
	return false;
}

formal_argument_info_extender& formal_argument_info_extender::operator=(formal_argument_info_extender const&) = default;

formal_argument_info_extender& formal_argument_info_extender::operator=(formal_argument_info_extender&& t_other) noexcept
{
	info_extender::operator=(std::move(t_other));
	return *this;
}

}
