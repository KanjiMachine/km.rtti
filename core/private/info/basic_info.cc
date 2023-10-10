//!
//! @file   info/basic_info.cc
//! @author KanjiMachine
//! @brief  Common base class for info objects.
//!

#include "info/basic_info.h"

// km.common
#include <km/scoped_value.h>

#include "assert_helper.h"
#include "extenders/info_extender.h"
#include "object.h"
#include "system_private.h"
#include "type.h"
#include "info/data.h"

namespace km::rtti::info
{

basic_info::basic_info() :
	m_data{}
{
	// Every info object requires the RTTI system in order to function.
	KM_RTTI_ASSERT(detail_rtti::system != nullptr, "Info objects require the RTTI system to function.");

	signal_type_removed.connect(*this, &basic_info::on_type_removed);
	extenders::signal_extender_removed.connect(*this, &basic_info::on_extender_removed);
}

basic_info::~basic_info()
{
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
	return m_data.try_emplace(t_uuid, std::move(t_data)).second;
}

bool basic_info::remove_data(uuid t_uuid)
{
	return m_data.erase(t_uuid) > 0;
}

void basic_info::clear_data()
{
	m_data.clear();
}

void basic_info::on_type_removed(type t_type)
{
	// Remove data whose object type is the type being removed.
	for (auto it = m_data.begin(); it != m_data.end();)
	{
		if (t_type == it->second.value.get_type())
		{
			it = m_data.erase(it);
		}
		else
		{
			++it;
		}
	}
}

void basic_info::on_extender_removed(extenders::info_extender const& t_extender)
{
	// Remove the data owned by the extender.
	for (auto it = m_data.begin(); it != m_data.end();)
	{
		if (&t_extender == it->second.owner)
		{
			it = m_data.erase(it);
		}
		else
		{
			++it;
		}
	}
}

}
