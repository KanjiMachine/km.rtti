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

bool Variable::IsGlobal() const
{
	return IsValid() && !m_pInfo->objectType.IsValid();
}

bool Variable::IsMember() const
{
	return IsValid() && m_pInfo->objectType.IsValid();
}

bool Variable::IsStaticMember() const
{
	return IsMember() && m_pInfo->traits.HasAny(info::VariableInfo::ETrait::Static);
}

bool Variable::IsNonStaticMember() const
{
	return IsMember() && !m_pInfo->traits.HasAny(info::VariableInfo::ETrait::Static);
}

std::string_view Variable::GetName() const
{
	if (m_pInfo)
	{
		return m_pInfo->name;
	}

	return {};
}

CvrType Variable::GetType() const
{
	if (m_pInfo)
	{
		return m_pInfo->type;
	}

	return {};
}

Type Variable::GetObjectType() const
{
	if (m_pInfo)
	{
		return m_pInfo->objectType;
	}

	return {};
}

namespace detail_Variable
{
static Object Create(CvrType t_type, void const volatile* t_pObject)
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
	if (IsGlobal() || IsStaticMember())
	{
		void const volatile* const pObject = m_pInfo->fnAccess(*m_pInfo, nullptr);
		if (pObject)
		{
			return detail_Variable::Create(m_pInfo->type, pObject);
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

	void const volatile* pObject = t_object.ConstVolatileCast(m_pInfo->objectType);
	if (pObject)
	{
		pObject = m_pInfo->fnAccess(*m_pInfo, pObject);
		if (pObject)
		{
			CvrType variableType = m_pInfo->type;
			if (t_object.IsConst())
			{
				variableType = variableType.AddConst();
			}
			if (t_object.IsVolatile())
			{
				variableType = variableType.AddVolatile();
			}
			return detail_Variable::Create(variableType, pObject);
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
