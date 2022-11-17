//!
//! @file   Info/FunctionInfo.cc
//! @author KanjiMachine
//! @brief  Description of a function.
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

FunctionInfo::FunctionInfo() :
  FunctionInfo(Type::Invalid())
{
}

FunctionInfo::FunctionInfo(Type t_objectType) :
  SafeInfo(),
  ExtendableInfo(&detail_FunctionInfo::FunctionInfoDataHandler),
  m_objectType(t_objectType),
  m_traits(ETrait::None),
  m_name(),
  m_returnType(),
  m_formalArguments(),
  m_fnInvoke(nullptr)
{
  if (!m_objectType.IsValid())
  {
    // This is a global function. Add it to the global registry.
    detail::s_pGlobalRegistry->AddFunction({ this });
  }
}

FunctionInfo::~FunctionInfo()
{
  if (!m_objectType.IsValid())
  {
    // This is a global function. Remove it from the global registry.
    detail::s_pGlobalRegistry->RemoveFunction({ this });
  }
}

bool FunctionInfo::SetTraits(Traits t_traits)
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

FormalArgumentInfo* FunctionInfo::GetFormalArgument(std::size_t t_index) const
{
  if (t_index < m_formalArguments.size())
  {
    return m_formalArguments[t_index].get();
  }

  return nullptr;
}

FormalArgumentInfo* FunctionInfo::AddFormalArgument(CvrType t_formalArgumentType)
{
  if (AddFormalArguments({ &t_formalArgumentType, 1 }))
  {
    return m_formalArguments.back().get();
  }

  return nullptr;
}

bool FunctionInfo::AddFormalArguments(Span<CvrType const> t_formalArgumentTypes)
{
  m_formalArguments.reserve(m_formalArguments.size() + t_formalArgumentTypes.size());
  for (CvrType formalArgumentType : t_formalArgumentTypes)
  {
    m_formalArguments.push_back(std::unique_ptr<FormalArgumentInfo>{ new FormalArgumentInfo(formalArgumentType) });
  }

  return true;
}

FormalArgumentInfo* FunctionInfo::AddFormalArgument(std::size_t t_index, CvrType t_formalArgumentType)
{
  if (t_index == m_formalArguments.size())
  {
    // Insert at end.
    return AddFormalArgument(t_formalArgumentType);
  }

  if (t_index < m_formalArguments.size())
  {
    auto const it = m_formalArguments.insert(m_formalArguments.cbegin() + t_index, std::unique_ptr<FormalArgumentInfo>{ new FormalArgumentInfo(t_formalArgumentType) });
    if (it != m_formalArguments.end())
    {
      return it->get();
    }
    // Insertion failed.
  }
  return nullptr;
}

bool FunctionInfo::RemoveFormalArgument(std::size_t t_index)
{
  if (t_index >= m_formalArguments.size())
  {
    return false;
  }

  m_formalArguments.erase(m_formalArguments.cbegin() + t_index);
  return true;
}

bool FunctionInfo::SetInvokeProxy(operations::FunctionInvoke t_fnInvoke)
{
  m_fnInvoke = t_fnInvoke;
  return true;
}
}
