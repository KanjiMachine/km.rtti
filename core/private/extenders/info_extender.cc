//!
//! @file   extenders/info_extender.cc
//! @author KanjiMachine
//! @brief  Info extension mechanism.
//!

#include "extenders/info_extender.h"

#include "info/data.h"

namespace km::rtti::extenders
{

KM_RTTI_API KM_GLOBAL_SIGNAL(signal_extender_removed, (info_extender const& /*t_extender*/));

info_extender::info_extender(info::basic_info* t_info, info_extender const* t_owner) :
	m_info{},
	m_owner{ t_owner ? t_owner : this }
{
	refresh_info(t_info);
}

info_extender::~info_extender()
{
	signal_extender_removed(*this);
}

bool info_extender::add_custom_data(uuid t_uuid, object&& t_data)
{
	if (m_info == nullptr)
	{
		return false;
	}

	return m_info->add_data(t_uuid, info::data{ std::move(t_data), m_owner });
}

void info_extender::refresh_info(info::basic_info* t_info)
{
	m_info = t_info;
}

}
