//!
//! @file   info/basic_info.cc
//! @author KanjiMachine
//! @brief  Common base class for info objects.
//!

#include "info/basic_info.h"

// km.common
#include <km/scoped_value.h>

#include "assert_helper.h"
#include "formal_argument.h"
#include "function.h"
#include "object.h"
#include "system_private.h"
#include "type.h"
#include "variable.h"
#include "info/data.h"
#include "info/formal_argument_info.h"
#include "info/function_info.h"
#include "info/type_info.h"
#include "info/variable_info.h"

namespace km::rtti::info
{

basic_info::basic_info() :
	m_data{},
	m_cleanup_handler{}
{
	// Every info object requires the RTTI system in order to function.
	KM_RTTI_ASSERT(detail_rtti::system != nullptr, "Info objects require the RTTI system to function.");
}

basic_info::~basic_info()
{
	KM_RTTI_ASSERT(m_data.empty() && m_cleanup_handler.empty(), "An info object still contains data and cleanup handlers. clear() hasn't been called in the specialized info object's destructor.");
}

object basic_info::get_data(uuid t_uuid) const
{
	auto const it = m_data.find(t_uuid);
	if (it != m_data.cend())
	{
		// Do not allow data to be modified.
		return it->second.value.const_reference();
	}

	return {};
}

bool basic_info::add_data(uuid t_uuid, data&& t_data)
{
	type const data_type = t_data.value.get_type();
	if (!data_type.is_valid())
	{
		// Cannot add empty data.
		return false;
	}

	// Try to reserve a spot for the new data.
	auto const [ it, added ] = m_data.try_emplace(t_uuid);
	if (!added)
	{
		return false;
	}

	// Check with the data handler if we can attach the data.
	if (!invoke_data_handler(t_data, true))
	{
		// The data handler refused the attachment.
		m_data.erase(it);
		return false;
	}

	// Move the data onto the map and add a cleanup handler that will remove the data automatically
	// if the data value's type is deleted before this data.
	it->second = std::move(t_data);
	data_type.m_info->add_cleanup_handler(*this);
	return true;
}

bool basic_info::remove_data(uuid t_uuid)
{
	auto const it = m_data.find(t_uuid);
	if (it == m_data.end())
	{
		return false;
	}

	remove_data(it);
	return true;
}

bool basic_info::add_cleanup_handler(cleanup_handler& t_handler)
{
	m_cleanup_handler.emplace(&t_handler);
	return true;
}

bool basic_info::remove_cleanup_handler(cleanup_handler& t_handler)
{
	auto const it = m_cleanup_handler.find(&t_handler);
	if (it == m_cleanup_handler.end())
	{
		// Handler not registered.
		return false;
	}

	m_cleanup_handler.erase(it);
	return true;
}

void basic_info::remove_extensions(extenders::info_extender const& t_owner)
{
	// Remove the data owned by the extender.
	for (auto it = m_data.begin(); it != m_data.end();)
	{
		if (&t_owner == it->second.owner)
		{
			it = remove_data(it);
		}
		else
		{
			++it;
		}
	}
}

void basic_info::cleanup()
{
	// Invoke all the cleanup handlers and remove them.
	// Convert the multiset to a set, which removes duplicates as we don't want to call the same handler more than once.
	std::set<cleanup_handler*> const cleanup_handlers(m_cleanup_handler.cbegin(), m_cleanup_handler.cend());
	m_cleanup_handler.clear();
	{
		// Disable query functions while we're executing the cleanup handlers.
		auto const inside_cleanup_handler = make_scoped_value(detail_rtti::is_inside_info_cleanup_handler, true);
		for (cleanup_handler* handler : cleanup_handlers)
		{
			KM_RTTI_ASSERT(handler, "invalid info cleanup handler pointer found!");
			handler->info_cleanup_callback(*this);
		}
	}

	// Remove all the data.
	for (auto it = m_data.begin(); it != m_data.end();)
	{
		it = remove_data(it);
	}
}

basic_info::data_map::iterator basic_info::remove_data(data_map::const_iterator t_where)
{
	// Invoke the data handler for removal; the return value doesn't matter.
	invoke_data_handler(t_where->second, false);

	// Remove the cleanup handler from the data value's type.
	type const data_type = t_where->second.value.get_type();
	data_type.m_info->remove_cleanup_handler(*this);

	// Finally, erase the data from the map.
	return m_data.erase(t_where);
}

void basic_info::remove_data_by_type(type t_type)
{
	for (auto it = m_data.begin(); it != m_data.end();)
	{
		if (t_type == it->second.value.get_type())
		{
			it = remove_data(it);
		}
		else
		{
			++it;
		}
	}
}

bool basic_info::invoke_data_handler(data const& t_data, bool t_added)
{
	if (t_data.handler)
	{
		switch (get_info_category())
		{
		case info_category::type:
			if (t_data.handler->type_handler)
			{
				return t_data.handler->type_handler({ static_cast<type_info*>(this) }, t_data.value, t_added);
			}
			break;

		case info_category::variable:
			if (t_data.handler->variable_handler)
			{
				return t_data.handler->variable_handler({ static_cast<variable_info*>(this) }, t_data.value, t_added);
			}
			break;

		case info_category::function:
			if (t_data.handler->function_handler)
			{
				return t_data.handler->function_handler({ static_cast<function_info*>(this) }, t_data.value, t_added);
			}
			break;

		case info_category::formal_argument:
			if (t_data.handler->formal_argument_handler)
			{
				return t_data.handler->formal_argument_handler({ static_cast<formal_argument_info*>(this) }, t_data.value, t_added);
			}
			break;

		default:
			KM_RTTI_ASSERT(false, "Info object has unknown info category '%zu'!", std::size_t(get_info_category()));
			return false;
		}
	}

	// Data is accepted by default if no handler is provided.
	return true;
}

void basic_info::info_cleanup_callback(basic_info& t_info)
{
	remove_data_by_type({ static_cast<type_info*>(&t_info) });
}

}
