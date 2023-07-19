//!
//! @file   extenders/function_info_extender.cc
//! @author KanjiMachine
//! @brief  Extender for functions.
//!

#include "extenders/function_info_extender.h"

#include "details/function_traits.h"
#include "extenders/formal_argument_info_extender.h"
#include "info/formal_argument_info.h"
#include "info/function_info.h"

namespace km::rtti::extenders
{

function_info_extender::function_info_extender(info::function_info* t_info, info_extender const* t_owner) :
	info_extender{ t_info, t_owner },
	m_next_formal_argument_counter{}
{
}

function_info_extender::~function_info_extender()
{
}

bool function_info_extender::mark_as_converter()
{
	info::function_info* const info = get_info();
	if (info == nullptr)
	{
		return false;
	}

	// Only constructors or potential conversion operators can be marked as converters.
	if (!function_helpers::may_be_converting_constructor(*info) && !function_helpers::may_be_conversion_operator(*info))
	{
		// This function cannot be a converter.
		return false;
	}

	return info->set_traits(info->get_traits() | info::function_trait::is_converter);
}

formal_argument_info_extender function_info_extender::add_formal_argument()
{
	return formal_argument_info_extender{ add_formal_argument_info(), get_owner() };
}

formal_argument_info_extender function_info_extender::add_formal_argument(std::string_view t_name)
{
	info::formal_argument_info* const argument_info = add_formal_argument_info();
	if (argument_info)
	{
		argument_info->set_name(t_name);
	}
	return formal_argument_info_extender{ argument_info, get_owner() };
}

formal_argument_info_extender function_info_extender::get_next_formal_argument()
{
	return formal_argument_info_extender{ get_next_formal_argument_info(), get_owner() };
}

formal_argument_info_extender function_info_extender::get_next_formal_argument(std::string_view t_name)
{
	info::formal_argument_info* const argument_info = get_next_formal_argument_info();
	if (argument_info)
	{
		argument_info->set_name(t_name);
	}
	return formal_argument_info_extender{ argument_info, get_owner() };
}

info::formal_argument_info* function_info_extender::add_formal_argument_info()
{
	info::function_info* const info = get_info();
	if (info == nullptr)
	{
		return nullptr;
	}

	auto new_argument_info = std::make_unique<info::formal_argument_info>();
	if (!info->add_formal_argument({ &new_argument_info , 1 }, get_owner()))
	{
		return nullptr;
	}

	return info->get_formal_arguments().back().data.get();
}

info::formal_argument_info* function_info_extender::get_next_formal_argument_info()
{
	info::function_info* const info = get_info();
	if (info == nullptr)
	{
		return nullptr;
	}

	if (m_next_formal_argument_counter >= info->get_formal_arguments().size())
	{
		return nullptr;
	}

	return info->get_formal_arguments()[m_next_formal_argument_counter++].data.get();
}

void function_info_extender::reset_formal_argument_counter()
{
	m_next_formal_argument_counter = 0;
}

}
