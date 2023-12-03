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

namespace detail_variable
{

static bool can_access(info::variable_info const& t_info) noexcept
{
	return (t_info.get_access_proxy() != nullptr);
}

static bool is_global(info::variable_info const& t_info) noexcept
{
	return !t_info.get_object_type().is_valid();
}

static bool is_member(info::variable_info const& t_info) noexcept
{
	return t_info.get_object_type().is_valid();
}

static bool is_static_member(info::variable_info const& t_info) noexcept
{
	return is_member(t_info) && (t_info.get_traits() & info::variable_trait::is_static);
}

static bool is_non_static_member(info::variable_info const& t_info) noexcept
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

bool variable::can_access() const noexcept
{
	return m_info && detail_variable::can_access(*m_info);
}

bool variable::is_global() const noexcept
{
	return m_info && detail_variable::is_global(*m_info);
}

bool variable::is_member() const noexcept
{
	return m_info && detail_variable::is_member(*m_info);
}

bool variable::is_static_member() const noexcept
{
	return m_info && detail_variable::is_static_member(*m_info);
}

bool variable::is_non_static_member() const noexcept
{
	return m_info && detail_variable::is_non_static_member(*m_info);
}

const_string_view variable::get_name() const noexcept
{
	if (m_info)
	{
		return m_info->get_name();
	}

	return {};
}

cvr_type variable::get_type() const noexcept
{
	if (m_info)
	{
		return m_info->get_type();
	}

	return {};
}

type variable::get_object_type() const noexcept
{
	if (m_info)
	{
		return m_info->get_object_type();
	}

	return {};
}

object variable::access() const
{
	if (can_access() && (detail_variable::is_global(*m_info) || detail_variable::is_static_member(*m_info)))
	{
		void const volatile* const member_value = m_info->get_access_proxy()(*m_info, nullptr);
		if (member_value)
		{
			object result;
			KM_RTTI_ASSERT(result.create(reference_initialization, m_info->get_type(), const_cast<void*>(member_value)));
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
		object const this_object = t_object.upcast(cvr_type{ m_info->get_object_type(), t_object.is_const(), false, true });
		void const* this_value = this_object.get_raw_const_pointer();
		if (this_value)
		{
			void const volatile* member_value = m_info->get_access_proxy()(*m_info, this_value);
			if (member_value)
			{
				cvr_type member_type = m_info->get_type();
				if (t_object.is_const())
				{
					member_type = member_type.with_const();
				}

				object result;
				KM_RTTI_ASSERT(result.create(reference_initialization, member_type, const_cast<void*>(member_value)));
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
