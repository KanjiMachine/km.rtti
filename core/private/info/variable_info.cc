//!
//! \file   info/variable_info.cc
//! \author KanjiMachine
//! \brief  Description of a variable.
//!

#include "info/variable_info.h"

#include "assert.h"
#include "registry.h"
#include "system_private.h"
#include "variable.h"

namespace km::rtti::info
{

namespace _variable_info
{

//! \brief Variable removed signal.
//! \param t_variable Identifier of the variable being removed.
static signal<variable /*t_variable*/> signal_removed;

}

variable_info::variable_info() :
	variable_info{ type::invalid() }
{
}

variable_info::variable_info(type t_object_type) :
	basic_info{},
	m_object_type{ t_object_type },
	m_traits{ variable_trait::none },
	m_name{},
	m_type{},
	m_access_proxy{}
{
	KM_RTTI_ASSERT(!t_object_type.is_valid() || t_object_type.is_object(), "km::rtti::info::variable_info: The object type must be either invalid or an object type.");

	if (!m_object_type.is_valid())
	{
		// This is a global variable. Add it to the global registry.
		KM_RTTI_ASSERT(
			detail_rtti::global_registry_instance != nullptr,
			"Variable info object cannot be constructed if the RTTI system is not available."
		);
		detail_rtti::global_registry_instance->add_variable(this);
	}
}

variable_info::~variable_info()
{
	_variable_info::signal_removed(this);

	if (!m_object_type.is_valid())
	{
		// This is a global variable. Remove it from the global registry.
		KM_RTTI_ASSERT_NOEXCEPT(
			detail_rtti::global_registry_instance != nullptr,
			"Variable info object cannot be destroyed if the RTTI system is not available."
		);
		detail_rtti::global_registry_instance->remove_variable(this);
	}
}

bool variable_info::set_traits(variable_traits t_traits) noexcept
{
	m_traits = t_traits;
	return true;
}

bool variable_info::set_name(const_string_view t_name) noexcept
{
	m_name = t_name;
	return true;
}

bool variable_info::set_type(cvr_type t_type) noexcept
{
	if (!t_type.is_valid() || t_type.get_unqualified_type().is_object())
	{
		m_type = t_type;
		return true;
	}
	return false;
}

bool variable_info::set_access_proxy(operations::variable_access t_access_proxy) noexcept
{
	m_access_proxy = t_access_proxy;
	return true;
}

}

namespace km::rtti
{

KM_RTTI_API signal_sink<variable> signal_variable_removed =
	info::_variable_info::signal_removed.sink();

}
