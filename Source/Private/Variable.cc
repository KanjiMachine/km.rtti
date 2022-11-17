//!
//! @file   Variable.cc
//! @author KanjiMachine
//! @brief  Lightweight reference to a variable info object.
//!

#include "Variable.h"

#include "Object.h"
#include "Type.h"

#include "Info/TypeInfo.h"
#include "Info/VariableInfo.h"

namespace km::rtti
{
namespace detail_Variable
{
static bool canAccess(info::VariableInfo const& t_info)
{
	return (t_info.GetAccessProxy() != nullptr);
}

static bool isGlobal(info::VariableInfo const& t_info)
{
	return !t_info.GetObjectType().IsValid();
}

static bool isMember(info::VariableInfo const& t_info)
{
	return t_info.GetObjectType().IsValid();
}

static bool isStaticMember(info::VariableInfo const& t_info)
{
	return isMember(t_info) && t_info.GetTraits().HasAny(info::VariableInfo::ETrait::Static);
}

static bool isNonStaticMember(info::VariableInfo const& t_info)
{
	return isMember(t_info) && !t_info.GetTraits().HasAny(info::VariableInfo::ETrait::Static);
}
}

Variable::Variable(info::VariableInfo* t_pInfo) noexcept :
	m_pInfo(t_pInfo)
{
}

Variable::Variable(Variable&& t_other) noexcept :
	m_pInfo(std::exchange(t_other.m_pInfo, nullptr))
{
}

Variable& Variable::operator=(Variable&& t_other) noexcept
{
	if (this != &t_other)
	{
		m_pInfo = std::exchange(t_other.m_pInfo, nullptr);
	}

	return *this;
}

bool Variable::CanAccess() const
{
	return m_pInfo && detail_Variable::canAccess(*m_pInfo);
}

bool Variable::IsGlobal() const
{
	return m_pInfo && detail_Variable::isGlobal(*m_pInfo);
}

bool Variable::IsMember() const
{
	return m_pInfo && detail_Variable::isMember(*m_pInfo);
}

bool Variable::IsStaticMember() const
{
	return m_pInfo && detail_Variable::isStaticMember(*m_pInfo);
}

bool Variable::IsNonStaticMember() const
{
	return m_pInfo && detail_Variable::isNonStaticMember(*m_pInfo);
}

std::string_view Variable::GetName() const
{
	if (m_pInfo)
	{
		return m_pInfo->GetName();
	}

	return {};
}

CvrType Variable::GetType() const
{
	if (m_pInfo)
	{
		return m_pInfo->GetType();
	}

	return {};
}

Type Variable::GetObjectType() const
{
	if (m_pInfo)
	{
		return m_pInfo->GetObjectType();
	}

	return {};
}

namespace detail_Variable
{
static Object createObject(CvrType t_type, void const volatile* t_pObject)
{
	Object object;
	if (t_type.IsVolatile())
	{
		if (t_type.IsConst())
		{
			object.Create(kConstVolatileReferenceConstruct, t_type.GetUnqualifiedType(), t_pObject);
		}
		else
		{
			object.Create(kVolatileReferenceConstruct, t_type.GetUnqualifiedType(), const_cast<void volatile*>(t_pObject));
		}
	}
	else
	{
		if (t_type.IsConst())
		{
			object.Create(kConstReferenceConstruct, t_type.GetUnqualifiedType(), const_cast<void const*>(t_pObject));
		}
		else
		{
			object.Create(kReferenceConstruct, t_type.GetUnqualifiedType(), const_cast<void*>(t_pObject));
		}
	}
	return object;
}
}

Object Variable::Access() const
{
	if (CanAccess() && (detail_Variable::isGlobal(*m_pInfo) || detail_Variable::isStaticMember(*m_pInfo)))
	{
		void const volatile* const pObject = m_pInfo->GetAccessProxy()(*m_pInfo, nullptr);
		if (pObject)
		{
			return detail_Variable::createObject(m_pInfo->GetType(), pObject);
		}
	}

	return {};
}

Object Variable::Access(Object const& t_object) const
{
	if (!IsNonStaticMember())
	{
		return Access();
	}

	if (CanAccess())
	{
		void const volatile* pObject = t_object.ConstVolatileCast(m_pInfo->GetObjectType());
		if (pObject)
		{
			pObject = m_pInfo->GetAccessProxy()(*m_pInfo, pObject);
			if (pObject)
			{
				CvrType variableType = m_pInfo->GetType();
				if (t_object.IsConst())
				{
					variableType = variableType.AddConst();
				}
				if (t_object.IsVolatile())
				{
					variableType = variableType.AddVolatile();
				}
				return detail_Variable::createObject(variableType, pObject);
			}
		}
	}

	return {};
}

Object Variable::GetData(km::Uuid t_dataUuid) const
{
	if (m_pInfo)
	{
		return m_pInfo->GetData(t_dataUuid);
	}

	return {};
}
}
