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

// C++
#include <utility>

namespace km::rtti::info
{
namespace detail_FunctionInfo
{
static bool functionInfoDataHandler(ExtendableInfo& t_info, DataHandler const& t_handler, Object const& t_data, bool t_isAdded)
{
	if (t_handler.fnHandlerFunction)
	{
		return t_handler.fnHandlerFunction({ &static_cast<FunctionInfo&>(t_info) }, t_data, t_isAdded);
	}

  return true;
}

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
  SafeInfo(),
  ExtendableInfo(&detail_FunctionInfo::functionInfoDataHandler),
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

bool FunctionInfo::AddFormalArguments(Span<std::unique_ptr<FormalArgumentInfo>> t_formalArguments, std::size_t t_beginIndex)
{
  // Check that all the formal arguments to add are valid.
  for (std::unique_ptr<FormalArgumentInfo> const& pFormalArgument : t_formalArguments)
  {
    if (pFormalArgument == nullptr)
    {
      return false;
    }
  }

  m_formalArguments.reserve(m_formalArguments.size() + t_formalArguments.size());
  if (t_beginIndex >= m_formalArguments.size())
  {
    // Append.
    std::copy(
      std::make_move_iterator(t_formalArguments.begin()),
      std::make_move_iterator(t_formalArguments.end()),
      std::back_inserter(m_formalArguments));
  }
  else
  {
    // Insert at t_beginIndex.
    std::copy(
      std::make_move_iterator(t_formalArguments.begin()),
      std::make_move_iterator(t_formalArguments.end()),
      std::inserter(m_formalArguments, m_formalArguments.begin() + t_beginIndex));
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
}
