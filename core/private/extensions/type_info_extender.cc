//!
//! @file   extensions/type_info_extender.cc
//! @author KanjiMachine
//! @brief  Extender for types.
//!

#include "extensions/type_info_extender.h"

#include "extensions/function_info_extender.h"
#include "extensions/variable_info_extender.h"
#include "info/function_info.h"
#include "info/type_info.h"
#include "info/variable_info.h"

namespace km::rtti::extensions
{

type_info_extender::type_info_extender(token const& t_token, info::type_info* t_info) :
	info_extender{ t_token, t_info }
{
}

type_info_extender::type_info_extender(type_info_extender const&) = default;

type_info_extender::type_info_extender(type_info_extender&& t_other) noexcept :
	info_extender{ std::move(t_other) }
{
}

type_info_extender::~type_info_extender()
{
}

bool type_info_extender::dont_use_object_local_storage()
{
	if (is_valid())
	{
		get_info().set_traits(get_info().get_traits() | info::type_trait::dont_use_object_local_storage);
		return true;
	}
	return false;
}

bool type_info_extender::set_enumerators_properties_function(operations::enumerator_properties t_enumerator_properties)
{
	if (is_valid())
	{
		return get_info().set_enumerator_properties_function(t_enumerator_properties);
	}
	return false;
}

bool type_info_extender::set_base_classes(span<info::base_class_info const> t_base_classes)
{
	if (is_valid())
	{
		return get_info().set_base_classes(t_base_classes);
	}
	return false;
}

variable_info_extender type_info_extender::add_variable(std::unique_ptr<info::variable_info> t_info)
{
	return variable_info_extender{ get_token(), add_variable_info(std::move(t_info)) };
}

function_info_extender type_info_extender::add_function(std::unique_ptr<info::function_info> t_info)
{
	return function_info_extender{ get_token(), add_function_info(std::move(t_info)) };
}

variable_info_extender type_info_extender::get_variable(std::size_t t_index)
{
	info::variable_info* variable_info = nullptr;
	if (is_valid())
	{
		info::type_info& info = get_info();
		if (info.get_variables().size() < t_index)
		{
			variable_info = info.get_variables()[t_index].data.get();
		}
	}
	return variable_info_extender{ get_token(), variable_info };
}

function_info_extender type_info_extender::get_function(std::size_t t_index)
{
	info::function_info* function_info = nullptr;
	if (is_valid())
	{
		info::type_info& info = get_info();
		if (info.get_functions().size() < t_index)
		{
			function_info = info.get_functions()[t_index].data.get();
		}
	}
	return function_info_extender{ get_token(), function_info };
}

type_info_extender& type_info_extender::operator=(type_info_extender const&) = default;

type_info_extender& type_info_extender::operator=(type_info_extender&& t_other) noexcept
{
	info_extender::operator=(std::move(t_other));
	return *this;
}

info::variable_info* type_info_extender::add_variable_info(std::unique_ptr<info::variable_info> t_info)
{
	if (is_valid() && get_info().add_variables({ &t_info, 1 }, &get_token()))
	{
		return get_info().get_variables().back().data.get();
	}
	return nullptr;
}

info::function_info* type_info_extender::add_function_info(std::unique_ptr<info::function_info> t_info)
{
	if (is_valid() && get_info().add_functions({ &t_info, 1 }, &get_token()))
	{
		return get_info().get_functions().back().data.get();
	}
	return nullptr;
}

}
