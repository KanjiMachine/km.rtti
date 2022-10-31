//!
//! @file   Info/VariableInfo.cc
//! @author KanjiMachine
//! @brief  Variable info object.
//!

#include "Info/VariableInfo.h"

#include "Registry.h"
#include "SystemPrivate.h"
#include "Variable.h"

namespace km::rtti::info
{
namespace detail_VariableInfo
{
static bool VariableInfoDataHandler(ExtendableInfo& t_info, DataHandler const& t_handler, Object const& t_data, bool t_isAdded)
{
	if (t_handler.fnHandlerVariable)
	{
		return t_handler.fnHandlerVariable({ &static_cast<VariableInfo&>(t_info) }, t_data, t_isAdded);
	}

  return true;
}
}

VariableInfo::VariableInfo(Type t_objectType) :
  SafeInfo(),
  ExtendableInfo(&detail_VariableInfo::VariableInfoDataHandler),
  objectType(t_objectType),
  traits(ETrait::None),
  name(),
  type(),
  fnAccess(nullptr)
{
  if (!objectType.IsValid())
  {
    // This is a global variable. Add it to the global registry.
    detail::s_pGlobalRegistry->AddVariable({ this });
  }
}

VariableInfo::~VariableInfo()
{
  if (!objectType.IsValid())
  {
    // This is a global variable. Remove it from the global registry.
    detail::s_pGlobalRegistry->RemoveVariable({ this });
  }
}
}
