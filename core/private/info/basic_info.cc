//!
//! \file   info/basic_info.cc
//! \author KanjiMachine
//! \brief  Common base class for info objects.
//!

#include "info/basic_info.h"

// km.common
#include <km/scoped_value.h>

#include "assert.h"
#include "extensions/token.h"
#include "object.h"
#include "system_private.h"
#include "type.h"
#include "info/extension.h"

namespace km::rtti::info
{

struct basic_info::info_data : extension<object> {};

basic_info::basic_info() :
	m_usage_counter{ 0 },
	m_data{}
{
	// Every info object requires the RTTI system in order to function.
	KM_RTTI_ASSERT(
		detail_rtti::system_instance != nullptr, "Info objects require the RTTI system to function.");

	signal_type_removed.connect(*this, &basic_info::on_type_removed);
	extensions::signal_token_removed.connect(*this, &basic_info::on_token_removed);
}

basic_info::~basic_info()
{
	KM_RTTI_ASSERT_NOEXCEPT(get_usage_counter() == 0, "km::rtti::info::basic_info: Cannot destroy an info object that is still in use.");
}

std::size_t basic_info::get_usage_counter() const noexcept
{
	return m_usage_counter.load(std::memory_order_relaxed);
}

void basic_info::up() noexcept
{
	// We're not entering a critical section.
	// The only important thing here is the atomicity and inter-thread visibility of the changes, so we use std::memory_order_relaxed.
	m_usage_counter.fetch_add(1, std::memory_order_relaxed);
}

void basic_info::down() noexcept
{
	m_usage_counter.fetch_sub(1, std::memory_order_relaxed);
}

object basic_info::get_data(uuid t_uuid) const
{
	auto const it = m_data.find(t_uuid);
	if (it != m_data.cend())
	{
		// Do not allow data to be modified.
		return it->second.data.const_reference();
	}

	return {};
}

bool basic_info::add_data(uuid t_uuid, object&& t_data, extensions::token const* t_token)
{
	auto const [it, added] = m_data.try_emplace(t_uuid);
	if (added)
	{
		it->second.data = std::move(t_data);
		it->second.owner = t_token;
		return true;
	}

	return false;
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
		if (t_type == it->second.data.get_type())
		{
			it = m_data.erase(it);
		}
		else
		{
			++it;
		}
	}
}

void basic_info::on_token_removed(extensions::token const* t_token)
{
	// Remove the data owned by the extension token.
	for (auto it = m_data.begin(); it != m_data.end();)
	{
		if (t_token == it->second.owner)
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
