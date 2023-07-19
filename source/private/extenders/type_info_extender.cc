//!
//! @file   extenders/type_info_extender.cc
//! @author KanjiMachine
//! @brief  Extender for types.
//!

#include "extenders/type_info_extender.h"

#include "extenders/function_info_extender.h"
#include "extenders/variable_info_extender.h"
#include "info/function_info.h"
#include "info/type_info.h"
#include "info/variable_info.h"

namespace km::rtti::extenders
{

type_info_extender::type_info_extender(info::type_info* t_info, info_extender const* t_owner) :
	info_extender{ t_info, t_owner }
{
}

type_info_extender::~type_info_extender()
{
}

bool type_info_extender::set_enumerators_properties_function(operations::enumerator_properties t_enumerator_properties)
{
	info::type_info* const info = get_type_info();
	if (info == nullptr)
	{
		return false;
	}

	return info->set_enumerator_properties_function(t_enumerator_properties);
}

bool type_info_extender::set_base_classes(span<info::base_class_info const> t_base_classes)
{
	info::type_info* const info = get_type_info();
	if (info == nullptr)
	{
		return false;
	}

	return info->set_base_classes(t_base_classes);
}

variable_info_extender type_info_extender::add_variable(std::unique_ptr<info::variable_info> t_info)
{
	return variable_info_extender{ add_variable_info(std::move(t_info)), get_owner() };
}

function_info_extender type_info_extender::add_function(std::unique_ptr<info::function_info> t_info)
{
	return function_info_extender{ add_function_info(std::move(t_info)), get_owner() };
}

variable_info_extender type_info_extender::get_variable(std::size_t t_index)
{
	info::variable_info* variable_info = nullptr;

	info::type_info* const info = get_type_info();
	if (info && (info->get_variables().size() < t_index))
	{
		variable_info = info->get_variables()[t_index].data.get();
	}

	return variable_info_extender{ variable_info, get_owner() };
}

function_info_extender type_info_extender::get_function(std::size_t t_index)
{
	info::function_info* function_info = nullptr;

	info::type_info* const info = get_type_info();
	if (info && (info->get_functions().size() < t_index))
	{
		function_info = info->get_functions()[t_index].data.get();
	}

	return function_info_extender{ function_info, get_owner() };
}

info::variable_info* type_info_extender::add_variable_info(std::unique_ptr<info::variable_info> t_info)
{
	info::type_info* const info = get_type_info();
	if (info == nullptr)
	{
		return nullptr;
	}

	if (!info->add_variables({ &t_info, 1 }, get_owner() ))
	{
		return nullptr;
	}

	return info->get_variables().back().data.get();
}

info::function_info* type_info_extender::add_function_info(std::unique_ptr<info::function_info> t_info)
{
	info::type_info* const info = get_type_info();
	if (info == nullptr)
	{
		return nullptr;
	}

	if (!info->add_functions({ &t_info, 1 }, get_owner()))
	{
		return nullptr;
	}

	return info->get_functions().back().data.get();
}

}
