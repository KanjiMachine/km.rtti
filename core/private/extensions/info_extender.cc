//!
//! @file   extensions/info_extender.cc
//! @author KanjiMachine
//! @brief  Info extension mechanism.
//!

#include "extensions/info_extender.h"

// C++
#include <utility>

#include "info/data.h"

namespace km::rtti::extensions
{

info_extender::info_extender() :
	info_extender{ nullptr, nullptr }
{
}

info_extender::info_extender(token const* t_token, info::basic_info* t_info) :
	m_info{ t_info },
	m_token{ t_token }
{
}

info_extender::info_extender(info_extender const&) = default;

info_extender::info_extender(info_extender&& t_other) noexcept :
	m_info{ std::exchange(t_other.m_info, nullptr) },
	m_token{ std::exchange(t_other.m_token, nullptr) }
{
}

info_extender::~info_extender()
{
}

bool info_extender::is_valid() const
{
	return m_info && m_token;
}

bool info_extender::add_custom_data(uuid t_uuid, object&& t_data)
{
	if (is_valid())
	{
		return m_info->add_data(t_uuid, std::move(t_data), m_token);
	}

	return false;
}

info_extender& info_extender::operator=(info_extender const&) = default;

info_extender& info_extender::operator=(info_extender&& t_other) noexcept
{
	if (this != &t_other)
	{
		m_info = std::exchange(t_other.m_info, nullptr);
		m_token = std::exchange(t_other.m_token, nullptr);
	}

	return *this;
}

}
