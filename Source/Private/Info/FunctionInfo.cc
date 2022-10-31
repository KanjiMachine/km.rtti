//!
//! @file   Info/FunctionInfo.cc
//! @author KanjiMachine
//! @brief  Function info object.
//!

#include "Info/FunctionInfo.h"

#include "Function.h"
#include "Registry.h"
#include "SystemPrivate.h"
#include "Info/FormalArgumentInfo.h"

namespace km::rtti::info
{
namespace detail_FunctionInfo
{
static bool FunctionInfoDataHandler(ExtendableInfo& t_info, DataHandler const& t_handler, Object const& t_data, bool t_isAdded)
{
	if (t_handler.fnHandlerFunction)
	{
		return t_handler.fnHandlerFunction({ &static_cast<FunctionInfo&>(t_info) }, t_data, t_isAdded);
	}

  return true;
}
}

FunctionInfo::FunctionInfo(Type t_objectType) :
  SafeInfo(),
  ExtendableInfo(&detail_FunctionInfo::FunctionInfoDataHandler),
  objectType(t_objectType),
  traits(ETrait::None),
  name(),
  returnType(),
  formalArguments(),
  fnInvoke(nullptr)
{
  if (!objectType.IsValid())
  {
    // This is a global function. Add it to the global registry.
    detail::s_pGlobalRegistry->AddFunction({ this });
  }
}

FunctionInfo::~FunctionInfo()
{
  if (!objectType.IsValid())
  {
    // This is a global function. Remove it from the global registry.
    detail::s_pGlobalRegistry->RemoveFunction({ this });
  }
}
}
