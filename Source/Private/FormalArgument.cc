//!
//! @file   FormalArgument.cc
//! @author KanjiMachine
//! @brief  Formal argument identifier.
//!

#include "FormalArgument.h"

#include "Object.h"
#include "Type.h"
#include "Info/FormalArgumentInfo.h"

// C++
#include <utility>

namespace km::rtti
{
FormalArgument::FormalArgument(info::FormalArgumentInfo* t_pInfo) noexcept :
	m_pInfo(t_pInfo)
{
}

FormalArgument::FormalArgument(FormalArgument&& t_other) noexcept :
	m_pInfo(std::exchange(t_other.m_pInfo, nullptr))
{
}

FormalArgument& FormalArgument::operator=(FormalArgument&& t_other) noexcept
{
	if (this != &t_other)
	{
		m_pInfo = std::exchange(t_other.m_pInfo, nullptr);
	}

	return *this;
}

std::string_view FormalArgument::GetName() const
{
	if (m_pInfo)
	{
		return m_pInfo->GetName();
	}

	return {};
}

CvrType FormalArgument::GetType() const
{
	if (m_pInfo)
	{
		return m_pInfo->GetType();
	}

	return {};
}

Object FormalArgument::GetDefaultValue() const
{
	if (m_pInfo)
	{
		// Do not allow default argument values to be modified.
		return m_pInfo->GetDefaultValue().ConstReference();
	}

	return {};
}

Object FormalArgument::GetData(km::Uuid t_dataUuid) const
{
	if (m_pInfo)
	{
		return m_pInfo->GetData(t_dataUuid);
	}

	return {};
}
}
