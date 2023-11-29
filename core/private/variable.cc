//!
//! @file   variable.cc
//! @author KanjiMachine
//! @brief  Lightweight reference to a variable info object.
//!

#include "variable.h"

#include "assert.h"
#include "info/type_info.h"
#include "info/variable_info.h"
#include "object.h"
#include "type.h"

namespace km::rtti
{

KM_RTTI_API KM_GLOBAL_SIGNAL(signal_variable_removed, (variable /*t_variable*/));

namespace variable_helpers
{

static bool can_access(info::variable_info const& t_info)
{
	return (t_info.get_access_proxy() != nullptr);
}

static bool is_global(info::variable_info const& t_info)
{
	return !t_info.get_object_type().is_valid();
}

static bool is_member(info::variable_info const& t_info)
{
	return t_info.get_object_type().is_valid();
}

static bool is_static_member(info::variable_info const& t_info)
{
	return is_member(t_info) && (t_info.get_traits() & info::variable_trait::is_static);
}

static bool is_non_static_member(info::variable_info const& t_info)
{
	return is_member(t_info) && !(t_info.get_traits() & info::variable_trait::is_static);
}

}

variable::variable(info::variable_info* t_info) noexcept :
	m_info{ t_info }
{
}

variable::variable(variable&& t_other) noexcept :
	m_info{ std::exchange(t_other.m_info, nullptr) }
{
}

variable& variable::operator=(variable&& t_other) noexcept
{
	if (this != &t_other)
	{
		m_info = std::exchange(t_other.m_info, nullptr);
	}

	return *this;
}

bool variable::can_access() const
{
	return m_info && variable_helpers::can_access(*m_info);
}

bool variable::is_global() const
{
	return m_info && variable_helpers::is_global(*m_info);
}

bool variable::is_member() const
{
	return m_info && variable_helpers::is_member(*m_info);
}

bool variable::is_static_member() const
{
	return m_info && variable_helpers::is_static_member(*m_info);
}

bool variable::is_non_static_member() const
{
	return m_info && variable_helpers::is_non_static_member(*m_info);
}

const_string_view variable::get_name() const
{
	if (m_info)
	{
		return m_info->get_name();
	}

	return {};
}

cvr_type variable::get_type() const
{
	if (m_info)
	{
		return m_info->get_type();
	}

	return {};
}

type variable::get_object_type() const
{
	if (m_info)
	{
		return m_info->get_object_type();
	}

	return {};
}

object variable::access() const
{
	if (can_access() && (variable_helpers::is_global(*m_info) || variable_helpers::is_static_member(*m_info)))
	{
		void const volatile* const member_data = m_info->get_access_proxy()(*m_info, nullptr);
		if (member_data)
		{
			object result;
			KM_RTTI_ASSERT(result.create(reference_initialization, m_info->get_type(), const_cast<void*>(member_data)));
			return result;
		}
	}

	return {};
}

object variable::access(object const& t_object) const
{
	if (!is_non_static_member())
	{
		return access();
	}

	if (can_access())
	{
		object const this_object = t_object.upcast(cvr_type{
			m_info->get_object_type(),
			t_object.is_const(),
			t_object.is_volatile()
		});
		void const volatile* member_data = this_object.get_raw_const_volatile_pointer();
		if (member_data)
		{
			member_data = m_info->get_access_proxy()(*m_info, member_data);
			if (member_data)
			{
				cvr_type member_type = m_info->get_type();
				if (t_object.is_const())
				{
					member_type = member_type.with_const();
				}
				if (t_object.is_volatile())
				{
					member_type = member_type.with_volatile();
				}

				object result;
				KM_RTTI_ASSERT(result.create(reference_initialization, member_type, const_cast<void*>(member_data)));
				return result;
			}
		}
	}

	return {};
}

object variable::get_data(km::uuid t_uuid) const
{
	if (m_info)
	{
		return m_info->get_data(t_uuid);
	}

	return {};
}

void variable::up() const noexcept
{
	if (m_info)
	{
		m_info->up();
	}
}

void variable::down() const noexcept
{
	if (m_info)
	{
		m_info->down();
	}
}

}
