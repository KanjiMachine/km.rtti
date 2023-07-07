//!
//! @file   extenders/formal_argument_info_extender.cc
//! @author KanjiMachine
//! @brief  Extender for formal arguments.
//!

#include "extenders/formal_argument_info_extender.h"

#include "info/formal_argument_info.h"

namespace km::rtti::extenders
{
FormalArgumentInfoExtender::FormalArgumentInfoExtender(info::FormalArgumentInfo* t_pInfo, InfoExtender const* t_pOwner) :
	InfoExtender(t_pInfo, t_pOwner)
{
}

FormalArgumentInfoExtender::~FormalArgumentInfoExtender()
{
}

bool FormalArgumentInfoExtender::SetName(std::string_view t_name)
{
	info::FormalArgumentInfo* const pInfo = GetInfo();
	if (pInfo == nullptr)
	{
		return false;
	}

	return pInfo->SetName(t_name);
}

bool FormalArgumentInfoExtender::SetDefaultValue(Object&& t_defaultValue)
{
	info::FormalArgumentInfo* const pInfo = GetInfo();
	if (pInfo == nullptr)
	{
		return false;
	}

	return pInfo->SetDefaultValue(std::move(t_defaultValue), GetOwner());
}
}
