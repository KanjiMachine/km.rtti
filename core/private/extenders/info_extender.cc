//!
//! @file   extenders/info_extender.cc
//! @author KanjiMachine
//! @brief  Info extension mechanism.
//!

#include "extenders/info_extender.h"

#include "info/data.h"

namespace km::rtti::extenders
{

info_extender::info_extender(info::basic_info* t_info, info_extender const* t_owner) :
	m_info{},
	m_owner{ t_owner ? t_owner : this }
{
	refresh_info(t_info);
}

info_extender::~info_extender()
{
	if (m_info)
	{
		m_info->remove_cleanup_handler(*this);
		// If this extender owns the extensions, then remove all of them.
		if (this == m_owner)
		{
			m_info->remove_extensions(*this);
		}
	}
}

bool info_extender::add_custom_data(uuid t_uuid, object&& t_data)
{
	return _add_data(t_uuid, std::move(t_data), nullptr);
}

void info_extender::refresh_info(info::basic_info* t_info)
{
	if (m_info == nullptr)
	{
		m_info = t_info;
		// Register a cleanup handler that will automatically reset the pointer if the info is deleted before this extender.
		m_info->add_cleanup_handler(*this);
	}
}

bool info_extender::_add_data(uuid t_uuid, object&& t_data, info::data_handler const* t_data_handler)
{
	if (m_info == nullptr)
	{
		return false;
	}

	return m_info->add_data(t_uuid, { std::move(t_data), t_data_handler, m_owner });
}

void info_extender::info_cleanup_callback(info::basic_info& t_info)
{
	if (m_info == &t_info)
	{
		m_info = nullptr;
	}
}

}
