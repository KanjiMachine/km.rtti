//!
//! @file   info/variable_info.cc
//! @author KanjiMachine
//! @brief  Description of a variable.
//!

#include "info/variable_info.h"

#include "assert_helper.h"
#include "registry.h"
#include "system_private.h"
#include "variable.h"

namespace km::rtti::info
{
VariableInfo::VariableInfo() :
	VariableInfo(Type::Invalid())
{
}

VariableInfo::VariableInfo(Type t_objectType) :
	BaseInfo(),
	m_objectType(t_objectType),
	m_traits(EVariableTrait::None),
	m_name(),
	m_type(),
	m_fnAccess(nullptr)
{
	if (!m_objectType.IsValid())
	{
		// This is a global variable. Add it to the global registry.
		KM_RTTI_ASSERT(detail_rtti::s_pGlobalRegistry != nullptr, "Variable info object cannot be constructed if the RTTI system is not available.");
		detail_rtti::s_pGlobalRegistry->AddVariable({ this });
	}
}

VariableInfo::~VariableInfo()
{
	// Remove all the attached data and execute the cleanup handlers while this info is still valid.
	Cleanup();

	if (!m_objectType.IsValid())
	{
		// This is a global variable. Remove it from the global registry.
		KM_RTTI_ASSERT(detail_rtti::s_pGlobalRegistry != nullptr, "Variable info object cannot be destroyed if the RTTI system is not available.");
		detail_rtti::s_pGlobalRegistry->RemoveVariable({ this });
	}
}

bool VariableInfo::SetTraits(VariableTraits t_traits)
{
	m_traits = t_traits;
	return true;
}

bool VariableInfo::SetName(std::string_view t_name)
{
	m_name = t_name;
	return true;
}

bool VariableInfo::SetType(CvrType t_type)
{
	m_type = t_type;
	return true;
}

bool VariableInfo::SetAccessProxy(operations::VariableAccess t_fnAccess)
{
	m_fnAccess = t_fnAccess;
	return true;
}
}
