//!
//! @file   info/basic_info.cc
//! @author KanjiMachine
//! @brief  Common base class for info objects.
//!

#include "info/basic_info.h"

// km.common
#include <km/scoped_value.h>

#include "assert_helper.h"
#include "object.h"
#include "system_private.h"
#include "type.h"
#include "info/data.h"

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
	KM_RTTI_ASSERT(m_data.empty() && m_cleanup_handler.empty(), "An info object still contains data and cleanup handlers. cleanup() hasn't been called in the specialized info object's destructor.");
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

	auto const [ it, added ] = m_data.try_emplace(t_uuid, std::move(t_data));
	if (!added)
	{
		return false;
	}

	if (data_type.is_valid())
	{
		// Add a cleanup handler that will remove the data automatically if the data value's type is deleted before this data.
		data_type.m_info->add_cleanup_handler(*this);
	}
	return true;
}

bool basic_info::remove_data(uuid t_uuid)
{
	auto const it = m_data.find(t_uuid);
	if (it == m_data.end())
	{
		// Data not found.
		return false;
	}

	clear_data(it->second);
	m_data.erase(it);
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
			clear_data(it->second);
			it = m_data.erase(it);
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

	for (auto& [uuid, data_object] : m_data)
	{
		clear_data(data_object);
	}
	m_data.clear();
}

void basic_info::clear_data(data& t_data)
{
	// Remove the cleanup handler from the data value's type.
	type const data_type = t_data.value.get_type();
	if (data_type.is_valid())
	{
		data_type.m_info->remove_cleanup_handler(*this);
	}
}

void basic_info::info_cleanup_callback(basic_info& t_info)
{
	// Remove all the data from this object whose type matches the info being removed.
	type const data_type{ static_cast<type_info*>(&t_info) };
	for (auto it = m_data.begin(); it != m_data.end();)
	{
		if (data_type == it->second.value.get_type())
		{
			clear_data(it->second);
			it = m_data.erase(it);
		}
		else
		{
			++it;
		}
	}
}

}
