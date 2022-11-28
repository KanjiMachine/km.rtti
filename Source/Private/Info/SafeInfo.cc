//!
//! @file   Info/SafeInfo.cc
//! @author KanjiMachine
//! @brief  Base class for info objects that can be extended with arbitrary data.
//!

#include "Info/SafeInfo.h"

#include "../SystemPrivate.h"

// C++
#include <set>

namespace km::rtti::info
{
SafeInfo::SafeInfo() :
  m_cleanupHandlers()
{
}

SafeInfo::~SafeInfo()
{
  // @todo Assert if there are still registered cleanup handlers, as it means the derived class did not call ExecuteCleanupHandlers().
}

bool SafeInfo::AddCleanupHandler(ISafeInfoCleanupHandler* t_pHandler)
{
  if (t_pHandler == nullptr)
  {
    return false;
  }

  m_cleanupHandlers.emplace(t_pHandler);
  return true;
}

bool SafeInfo::RemoveCleanupHandler(ISafeInfoCleanupHandler* t_pHandler)
{
  auto const it = m_cleanupHandlers.find(t_pHandler);
  if (it == m_cleanupHandlers.end())
  {
    // Handler not registered.
    return false;
  }

  m_cleanupHandlers.erase(it);
  return true;
}

void SafeInfo::ExecuteCleanupHandlers()
{
  // Convert the multiset to a set, which removes duplicates as we don't want to call the same handler more than once.
  std::set<ISafeInfoCleanupHandler*> const cleanupHandlers(m_cleanupHandlers.cbegin(), m_cleanupHandlers.cend());
  m_cleanupHandlers.clear();

  {
    // This helper class provides an RAII pattern to set the flag s_isInsideSafeInfoHandler that disables
    // query functions in the global_registry namespace while the handlers are being invoked. This approach
    // works also in case ExecuteCleanupHandlers() ends up being called inside another ExecuteCleanupHandlers().
    // @todo Make this class a generic utility in KM.Common.
    class ScopedSetter
    {
    public:
      ScopedSetter() :
        m_previousValue(detail_rtti::s_isInsideSafeInfoHandler)
      {
        detail_rtti::s_isInsideSafeInfoHandler = true;
      }

      ~ScopedSetter()
      {
        detail_rtti::s_isInsideSafeInfoHandler = m_previousValue;
      }

    private:
      bool m_previousValue;
    } scopedSetter;

    for (ISafeInfoCleanupHandler* pHandler : cleanupHandlers)
    {
      // @todo Assert pHandler.
      pHandler->SafeInfoCleanupCallback(*this);
    }
  }
}
}
