//!
//! @file   Function.cc
//! @author KanjiMachine
//! @brief  Lightweight reference to a function info object and with a safer API.
//!

#include "Function.h"

#include "Object.h"
#include "Type.h"

#include "Details/FunctionInvocation.h"
#include "Details/FunctionTraits.h"
#include "Info/FormalArgumentInfo.h"
#include "Info/FunctionInfo.h"

// KM.Common
#include <KM/SpanUtils.h>

// C++
#include <algorithm>
#include <array>
#include <vector>

namespace km::rtti
{
Function::Function(info::FunctionInfo* t_pInfo) noexcept :
	m_pInfo(t_pInfo)
{
}

Function::Function(Function&& t_other) noexcept :
	m_pInfo(std::exchange(t_other.m_pInfo, nullptr))
{
}

Function& Function::operator=(Function&& t_other) noexcept
{
	if (this != &t_other)
	{
		m_pInfo = std::exchange(t_other.m_pInfo, nullptr);
	}

	return *this;
}

bool Function::IsInvokable() const
{
	return IsValid() &&
		m_pInfo->GetInvokeProxy() &&
		m_pInfo->GetReturnType().IsValid() &&
		// All the formal arguments must be valid.
		std::all_of(
			m_pInfo->GetFormalArguments().cbegin(),
			m_pInfo->GetFormalArguments().cend(),
			[](std::unique_ptr<info::FormalArgumentInfo> const& t_pFormalArgumentInfo) -> bool { return t_pFormalArgumentInfo->GetType().IsValid(); });
}

bool Function::IsGlobal() const
{
	return m_pInfo && detail_rtti::isGlobal(*m_pInfo);
}

bool Function::IsMember() const
{
	return m_pInfo && detail_rtti::isMember(*m_pInfo);
}

bool Function::IsStaticMember() const
{
	return m_pInfo && detail_rtti::isStaticMember(*m_pInfo);
}

bool Function::IsNonStaticMember() const
{
	return m_pInfo && detail_rtti::isNonStaticMember(*m_pInfo);
}

bool Function::IsConst() const
{
	return m_pInfo && detail_rtti::isConst(*m_pInfo);
}

bool Function::IsVolatile() const
{
	return m_pInfo && detail_rtti::isVolatile(*m_pInfo);
}

bool Function::IsConstructor() const
{
	return m_pInfo && detail_rtti::isConstructor(*m_pInfo);
}

bool Function::IsConvertingConstructor() const
{
	return m_pInfo && detail_rtti::isConvertingConstructor(*m_pInfo);
}

bool Function::IsConversionOperator() const
{
	return m_pInfo && detail_rtti::isConversionOperator(*m_pInfo);
}

std::string_view Function::GetName() const
{
	if (m_pInfo)
	{
		return m_pInfo->GetName();
	}

	return {};
}

Type Function::GetObjectType() const
{
	if (m_pInfo)
	{
		return m_pInfo->GetObjectType();
	}

	return {};
}

CvrType Function::GetObjectCvType() const
{
	if (m_pInfo)
	{
		if (detail_rtti::isNonStaticMember(*m_pInfo))
		{
			return CvrType{ m_pInfo->GetObjectType(), m_pInfo->GetTraits() & info::EFunctionTrait::Const, m_pInfo->GetTraits() & info::EFunctionTrait::Volatile };
		}
		else
		{
			return CvrType{ m_pInfo->GetObjectType() };
		}
	}

	return {};
}

CvrType Function::GetReturnType() const
{
	if (m_pInfo)
	{
		return m_pInfo->GetReturnType();
	}

	return {};
}

std::size_t Function::GetFormalArgumentsCount() const
{
	if (m_pInfo)
	{
		return m_pInfo->GetFormalArguments().size();
	}

	return 0;
}

CvrType Function::GetFormalArgumentType(std::size_t t_index) const
{
	if (m_pInfo && (t_index < m_pInfo->GetFormalArguments().size()))
	{
		info::FormalArgumentInfo const* const pArgumentInfo = m_pInfo->GetFormalArguments()[t_index].get();
		// @todo Assert pArgumentInfo.
		return pArgumentInfo->GetType();
	}

	return {};
}

std::string_view Function::GetFormalArgumentName(std::size_t t_index) const
{
	if (m_pInfo && (t_index < m_pInfo->GetFormalArguments().size()))
	{
		info::FormalArgumentInfo const* const pArgumentInfo = m_pInfo->GetFormalArguments()[t_index].get();
		// @todo Assert pArgumentInfo.
		return pArgumentInfo->GetName();
	}

	return {};
}

Object Function::GetFormalArgumentDefaultValue(std::size_t t_index) const
{
	if (m_pInfo && (t_index < m_pInfo->GetFormalArguments().size()))
	{
		info::FormalArgumentInfo const* const pArgumentInfo = m_pInfo->GetFormalArguments()[t_index].get();
		// @todo Assert pArgumentInfo.
		// Do not allow default argument values to be modified.
		return pArgumentInfo->GetDefaultValue().ConstReference();
	}

	return {};
}

std::optional<Object> Function::Invoke(Span<Object const> t_arguments) const
{
	if ((IsGlobal() || IsStaticMember()) && IsInvokable())
	{
		auto result = std::make_optional<Object>();
		detail_rtti::ObjectReturnValue returnValue(result.value(), m_pInfo->GetReturnType());
		if (detail_rtti::invoke(*m_pInfo, returnValue, nullptr, t_arguments))
		{
			// Function call succeeded.
			return result;
		}
		// Function call failed.
	}

	return std::nullopt;
}

std::optional<Object> Function::Invoke(Object const& t_thisObject, Span<Object const> t_arguments) const
{
	if (!IsNonStaticMember())
	{
		// t_thisObject doesn't matter.
		return Invoke(t_arguments);
	}

	if (IsInvokable())
	{
		// Extract 'this' from t_thisObject, matching also the cv-qualifiers.
		void const volatile* pThis = nullptr;
		if (m_pInfo->GetTraits().HasAny(info::EFunctionTrait::Volatile))
		{
			if (m_pInfo->GetTraits().HasAny(info::EFunctionTrait::Const))
			{
				pThis = t_thisObject.ConstVolatileCast(m_pInfo->GetObjectType());
			}
			else
			{
				pThis = t_thisObject.VolatileCast(m_pInfo->GetObjectType());
			}
		}
		else
		{
			if (m_pInfo->GetTraits().HasAny(info::EFunctionTrait::Const))
			{
				pThis = t_thisObject.ConstCast(m_pInfo->GetObjectType());
			}
			else
			{
				pThis = t_thisObject.Cast(m_pInfo->GetObjectType());
			}
		}

		if (pThis)
		{
			// 'this' is compatible.
			auto result = std::make_optional<Object>();
			detail_rtti::ObjectReturnValue returnValue(result.value(), m_pInfo->GetReturnType());
			if (detail_rtti::invoke(*m_pInfo, returnValue, const_cast<void*>(pThis), t_arguments))
			{
				// Function call succeeded.
				return result;
			}
			// Function call failed.
		}
	}

	return std::nullopt;
}

Object Function::GetData(km::Uuid t_dataUuid) const
{
	if (m_pInfo)
	{
		return m_pInfo->GetData(t_dataUuid);
	}

	return {};
}

Object Function::GetFormalArgumentData(std::size_t t_index, km::Uuid t_dataUuid) const
{
	if (m_pInfo && (t_index < m_pInfo->GetFormalArguments().size()))
	{
		info::FormalArgumentInfo const* const pArgumentInfo = m_pInfo->GetFormalArguments()[t_index].get();
		// @todo Assert pArgumentInfo.
		return pArgumentInfo->GetData(t_dataUuid);
	}

	return {};
}
}
