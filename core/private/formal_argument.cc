//!
//! \file   formal_argument.cc
//! \author KanjiMachine
//! \brief  Formal argument identifier.
//!

#include "formal_argument.h"

// C++
#include <utility>

#include "object.h"
#include "type.h"
#include "info/formal_argument_info.h"

namespace km::rtti
{

KM_RTTI_API KM_GLOBAL_SIGNAL(signal_formal_argument_removed, (formal_argument /*t_formal_argument*/));

formal_argument::formal_argument(info::formal_argument_info* t_info) noexcept :
	m_info{ t_info }
{
}

formal_argument::formal_argument(formal_argument&& t_other) noexcept :
	m_info{ std::exchange(t_other.m_info, nullptr) }
{
}

formal_argument& formal_argument::operator=(formal_argument&& t_other) noexcept
{
	if (this != &t_other)
	{
		m_info = std::exchange(t_other.m_info, nullptr);
	}

	return *this;
}

const_string_view formal_argument::get_name() const noexcept
{
	if (m_info)
	{
		return m_info->get_name();
	}

	return {};
}

cvr_type formal_argument::get_type() const noexcept
{
	if (m_info)
	{
		return m_info->get_type();
	}

	return {};
}

object formal_argument::get_default_value() const noexcept
{
	if (m_info)
	{
		// Do not allow default argument values to be modified.
		return m_info->get_default_value().const_reference();
	}

	return {};
}

object formal_argument::get_data(km::uuid t_uuid) const
{
	if (m_info)
	{
		return m_info->get_data(t_uuid);
	}

	return {};
}

void formal_argument::up() const noexcept
{
	if (m_info)
	{
		m_info->up();
	}
}

void formal_argument::down() const noexcept
{
	if (m_info)
	{
		m_info->down();
	}
}

}
