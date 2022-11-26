//!
//! @file   Info/VariableInfo.cc
//! @author KanjiMachine
//! @brief  Description of a variable.
//!

#include "Info/VariableInfo.h"

#include "Registry.h"
#include "SystemPrivate.h"
#include "Variable.h"

namespace km::rtti::info
{
namespace detail_VariableInfo
{
static bool variableInfoDataHandler(ExtendableInfo& t_info, DataHandler const& t_handler, Object const& t_data, bool t_isAdded)
{
	if (t_handler.fnHandlerVariable)
	{
		return t_handler.fnHandlerVariable({ &static_cast<VariableInfo&>(t_info) }, t_data, t_isAdded);
	}

  return true;
}
}

VariableInfo::VariableInfo() :
  VariableInfo(Type::Invalid())
{
}

VariableInfo::VariableInfo(Type t_objectType) :
  SafeInfo(),
  ExtendableInfo(&detail_VariableInfo::variableInfoDataHandler),
  m_objectType(t_objectType),
  m_traits(EVariableTrait::None),
  m_name(),
  m_type(),
  m_fnAccess(nullptr)
{
  if (!m_objectType.IsValid())
  {
    // This is a global variable. Add it to the global registry.
    detail::s_pGlobalRegistry->AddVariable({ this });
  }
}

VariableInfo::~VariableInfo()
{
  if (!m_objectType.IsValid())
  {
    // This is a global variable. Remove it from the global registry.
    detail::s_pGlobalRegistry->RemoveVariable({ this });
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
