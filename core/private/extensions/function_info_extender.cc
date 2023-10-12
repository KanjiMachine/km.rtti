//!
//! @file   extensions/function_info_extender.cc
//! @author KanjiMachine
//! @brief  Extender for functions.
//!

#include "extensions/function_info_extender.h"

#include "details/function_traits.h"
#include "extensions/formal_argument_info_extender.h"
#include "info/formal_argument_info.h"
#include "info/function_info.h"

namespace km::rtti::extensions
{

function_info_extender::function_info_extender() :
	info_extender{},
	m_next_formal_argument_counter{}
{
}

function_info_extender::function_info_extender(token const* t_token, info::function_info* t_info) :
	info_extender{ t_token, t_info },
	m_next_formal_argument_counter{}
{
}

function_info_extender::function_info_extender(function_info_extender const&) = default;

function_info_extender::function_info_extender(function_info_extender&& t_other) noexcept :
	info_extender{ std::move(t_other) },
	m_next_formal_argument_counter{ std::exchange(t_other.m_next_formal_argument_counter, 0) }
{
}

function_info_extender::~function_info_extender()
{
}

bool function_info_extender::mark_as_converter()
{
	if (is_valid())
	{
		info::function_info& info = get_info();
		if (function_helpers::may_be_converting_constructor(info) || function_helpers::may_be_conversion_operator(info))
		{
			return info.set_traits(info.get_traits() | info::function_trait::is_converter);
		}
	}
	return false;
}

formal_argument_info_extender function_info_extender::add_formal_argument()
{
	return formal_argument_info_extender{ get_token(), add_formal_argument_info() };
}

formal_argument_info_extender function_info_extender::add_formal_argument(std::string_view t_name)
{
	if (is_valid())
	{
		info::formal_argument_info* const argument_info = add_formal_argument_info();
		if (argument_info)
		{
			argument_info->set_name(t_name);
			return formal_argument_info_extender{ get_token(), argument_info };
		}
	}
	return {};
}

formal_argument_info_extender function_info_extender::get_next_formal_argument()
{
	return formal_argument_info_extender{ get_token(), get_next_formal_argument_info() };
}

formal_argument_info_extender function_info_extender::get_next_formal_argument(std::string_view t_name)
{
	if (is_valid())
	{
		info::formal_argument_info* const argument_info = get_next_formal_argument_info();
		if (argument_info)
		{
			argument_info->set_name(t_name);
			return formal_argument_info_extender{ get_token(), argument_info };
		}
	}
	return {};
}

function_info_extender& function_info_extender::operator=(function_info_extender const&) = default;

function_info_extender& function_info_extender::operator=(function_info_extender&& t_other) noexcept
{
	info_extender::operator=(std::move(t_other));
	if (this != &t_other)
	{
		m_next_formal_argument_counter = std::exchange(t_other.m_next_formal_argument_counter, 0);
	}
	return *this;
}

info::formal_argument_info* function_info_extender::add_formal_argument_info()
{
	if (is_valid())
	{
		info::function_info& info = get_info();
		auto new_argument_info = std::make_unique<info::formal_argument_info>();
		if (info.add_formal_argument({ &new_argument_info , 1 }, get_token()))
		{
			return info.get_formal_arguments().back().data.get();
		}
	}
	return nullptr;
}

info::formal_argument_info* function_info_extender::get_next_formal_argument_info()
{
	if (is_valid())
	{
		info::function_info& info = get_info();
		if (m_next_formal_argument_counter < info.get_formal_arguments().size())
		{
			return info.get_formal_arguments()[m_next_formal_argument_counter++].data.get();
		}
	}
	return nullptr;
}

void function_info_extender::reset_formal_argument_counter()
{
	m_next_formal_argument_counter = 0;
}

}
