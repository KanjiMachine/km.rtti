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
VariableInfo::VariableInfo() :
  VariableInfo(Type::Invalid())
{
}

VariableInfo::VariableInfo(Type t_objectType) :
  SafeInfo(),
  ExtendableInfo(),
  m_objectType(t_objectType),
  m_traits(EVariableTrait::None),
  m_name(),
  m_type(),
  m_fnAccess(nullptr)
{
  if (!m_objectType.IsValid())
  {
    // This is a global variable. Add it to the global registry.
    detail_rtti::s_pGlobalRegistry->AddVariable({ this });
  }
}

VariableInfo::~VariableInfo()
{
  // Remove all the attached data and execute the cleanup handlers while this info is still valid.
  RemoveAllData();
  ExecuteCleanupHandlers();

  if (!m_objectType.IsValid())
  {
    // This is a global variable. Remove it from the global registry.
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

bool VariableInfo::ExecuteDataHandler(DataHandler const& t_dataHandler, Object const& t_data, bool t_isAdded)
{
  if (t_dataHandler.fnHandlerVariable == nullptr)
  {
    // Accept the new data by default.
    return true;
  }

  return t_dataHandler.fnHandlerVariable({ this }, t_data, t_isAdded);
}
}
