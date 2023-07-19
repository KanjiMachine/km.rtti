//!
//! @file   info/variable_info.cc
//! @author KanjiMachine
//! @brief  Description of a variable.
//!

#include "info/variable_info.h"

#include "assert_helper.h"
#include "registry.h"
#include "system_private.h"
#include "variable.h"

namespace km::rtti::info
{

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
	if (!m_object_type.is_valid())
	{
		// This is a global variable. Add it to the global registry.
		KM_RTTI_ASSERT(detail_rtti::global_registry != nullptr, "variable info object cannot be constructed if the RTTI system is not available.");
		detail_rtti::global_registry->add_variable({ this });
	}
}

variable_info::~variable_info()
{
	// Remove all the attached data and execute the cleanup handlers while this info is still valid.
	cleanup();

	if (!m_object_type.is_valid())
	{
		// This is a global variable. Remove it from the global registry.
		KM_RTTI_ASSERT(detail_rtti::global_registry != nullptr, "variable info object cannot be destroyed if the RTTI system is not available.");
		detail_rtti::global_registry->remove_variable({ this });
	}
}

bool variable_info::set_traits(variable_traits t_traits)
{
	m_traits = t_traits;
	return true;
}

bool variable_info::set_name(std::string_view t_name)
{
	m_name = t_name;
	return true;
}

bool variable_info::set_type(cvr_type t_type)
{
	m_type = t_type;
	return true;
}

bool variable_info::set_access_proxy(operations::variable_access t_access_proxy)
{
	m_access_proxy = t_access_proxy;
	return true;
}

}
