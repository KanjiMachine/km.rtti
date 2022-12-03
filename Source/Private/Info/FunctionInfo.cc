//!
//! @file   Info/FunctionInfo.cc
//! @author KanjiMachine
//! @brief  Description of a function.
//!

#include "Info/FunctionInfo.h"

#include "AssertHelper.h"
#include "Function.h"
#include "Registry.h"
#include "SystemPrivate.h"
#include "Info/FormalArgumentInfo.h"

// C++
#include <utility>

namespace km::rtti::info
{
namespace detail_FunctionInfo
{
// @todo Unify with detail_TypeInfo::sumWithLimit().
static std::size_t sumWithLimit(std::size_t t_a, std::size_t t_b, std::size_t t_limit)
{
	std::size_t const result = t_a + t_b;
	// If an overflow occurs then the limit has been exceeded for sure.
	if ((result > t_limit) || (result < t_a))
	{
		return t_limit;
	}
	return result;
}
}

FunctionInfo::FunctionInfo() :
	FunctionInfo(Type::Invalid())
{
}

FunctionInfo::FunctionInfo(Type t_objectType) :
	BaseInfo(),
	m_objectType(t_objectType),
	m_traits(EFunctionTrait::None),
	m_name(),
	m_returnType(),
	m_formalArguments(),
	m_fnInvoke(nullptr)
{
	if (!m_objectType.IsValid())
	{
		// This is a global function. Add it to the global registry.
		KM_RTTI_ASSERT(detail_rtti::s_pGlobalRegistry != nullptr, "Function info object cannot be constructed if the RTTI system is not available.");
		detail_rtti::s_pGlobalRegistry->AddFunction({ this });
	}
}

FunctionInfo::~FunctionInfo()
{
	// Remove all the attached data and execute the cleanup handlers while this info is still valid.
	Cleanup();

	if (!m_objectType.IsValid())
	{
		// This is a global function. Remove it from the global registry.
		KM_RTTI_ASSERT(detail_rtti::s_pGlobalRegistry != nullptr, "Function info object cannot be destroyed if the RTTI system is not available.");
		detail_rtti::s_pGlobalRegistry->RemoveFunction({ this });
	}
}

bool FunctionInfo::SetTraits(FunctionTraits t_traits)
{
	m_traits = t_traits;
	return true;
}

bool FunctionInfo::SetName(std::string_view t_name)
{
	m_name = t_name;
	return true;
}

bool FunctionInfo::SetReturnType(CvrType t_returnType)
{
	m_returnType = t_returnType;
	return true;
}

bool FunctionInfo::AddFormalArguments(Span<std::unique_ptr<FormalArgumentInfo>> t_formalArguments, extenders::InfoExtender const* t_pOwner, std::size_t t_beginIndex)
{
	// Check that all the formal arguments to add are valid.
	for (std::unique_ptr<FormalArgumentInfo> const& pFormalArgument : t_formalArguments)
	{
		if (pFormalArgument == nullptr)
		{
			return false;
		}
	}

	auto fnInsert =
		[t_pOwner](std::unique_ptr<FormalArgumentInfo> t_pInfo) -> FormalArgumentData
		{
			return { std::move(t_pInfo), t_pOwner };
		};

	m_formalArguments.reserve(m_formalArguments.size() + t_formalArguments.size());
	if (t_beginIndex >= m_formalArguments.size())
	{
		// Append.
		std::transform(
			std::make_move_iterator(t_formalArguments.begin()),
			std::make_move_iterator(t_formalArguments.end()),
			std::back_inserter(m_formalArguments),
			fnInsert);
	}
	else
	{
		// Insert at t_beginIndex.
		std::transform(
			std::make_move_iterator(t_formalArguments.begin()),
			std::make_move_iterator(t_formalArguments.end()),
			std::inserter(m_formalArguments, m_formalArguments.begin() + t_beginIndex),
			fnInsert);
	}
	return true;
}

bool FunctionInfo::RemoveFormalArguments(std::size_t t_beginIndex, std::size_t t_count)
{
	std::size_t const beginIndex = std::min(t_beginIndex, m_formalArguments.size());
	std::size_t const endIndex = detail_FunctionInfo::sumWithLimit(beginIndex, t_count, m_formalArguments.size());
	if (beginIndex == endIndex)
	{
		// Nothing to erase.
		return false;
	}

	m_formalArguments.erase(m_formalArguments.cbegin() + beginIndex, m_formalArguments.cbegin() + endIndex);
	return true;
}

bool FunctionInfo::SetInvokeProxy(operations::FunctionInvoke t_fnInvoke)
{
	m_fnInvoke = t_fnInvoke;
	return true;
}

void FunctionInfo::RemoveExtensions(extenders::InfoExtender const& t_owner)
{
	BaseInfo::RemoveExtensions(t_owner);

	auto const fnFilter =
		[&t_owner](FormalArgumentData const& t_data) -> bool
		{
			if (&t_owner == t_data.pOwner)
			{
				return true;
			}

			// The formal argument is not removed, but it might have extensions owned by t_owner.
			t_data.data->RemoveExtensions(t_owner);
			return false;
		};

	m_formalArguments.erase(
		std::remove_if(
			m_formalArguments.begin(),
			m_formalArguments.end(),
			fnFilter),
		m_formalArguments.end());
}
}
