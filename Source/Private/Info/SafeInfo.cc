//!
//! @file   Info/SafeInfo.cc
//! @author KanjiMachine
//! @brief  Base class for info objects that can be extended with arbitrary data.
//!

#include "Info/SafeInfo.h"

// C++
#include <algorithm>

namespace km::rtti::info
{
SafeInfo::SafeInfo() :
  m_cleanupHandlers()
{
}

SafeInfo::~SafeInfo()
{
}

bool SafeInfo::AddHandler(HandlerInfo&& t_handler)
{
  if (std::find(m_cleanupHandlers.cbegin(), m_cleanupHandlers.cend(), t_handler) != m_cleanupHandlers.cend())
  {
    return false;
  }

  m_cleanupHandlers.emplace_back(std::move(t_handler));
  return true;
}

bool SafeInfo::RemoveHandler(HandlerInfo const& t_handler)
{
  auto const it = std::remove(m_cleanupHandlers.begin(), m_cleanupHandlers.end(), t_handler);
  if (it == m_cleanupHandlers.end())
  {
    return false;
  }

  m_cleanupHandlers.erase(it, m_cleanupHandlers.end());
  return true;
}

void SafeInfo::ExecuteCleanupHandlers()
{
  auto const cleanupHandlers = std::move(m_cleanupHandlers);
  for (auto const& handlerInfo : cleanupHandlers)
  {
    if (handlerInfo.fnHandler)
    {
      handlerInfo.fnHandler(*this, handlerInfo.pState);
    }
  }
}
}
