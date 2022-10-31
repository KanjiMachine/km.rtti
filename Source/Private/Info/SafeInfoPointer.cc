//!
//! @file   Info/SafeInfoPointer.cc
//! @author KanjiMachine
//! @brief  Pointer to SafeInfo objects.
//!

#include "Info/SafeInfoPointer.h"

#include "Info/SafeInfo.h"

// C++
#include <memory>
#include <utility>

namespace km::rtti::info
{
SafeInfoPointer::SafeInfoPointer() :
  SafeInfoPointer(nullptr, nullptr)
{
}

SafeInfoPointer::SafeInfoPointer(SafeInfo* t_pInfo, Deleter t_fnDeleter) :
  m_pInfo(t_pInfo),
  m_fnDeleter(t_fnDeleter)
{
}

SafeInfoPointer::SafeInfoPointer(SafeInfoPointer&& t_other) noexcept :
  m_pInfo(std::exchange(t_other.m_pInfo, nullptr)),
  m_fnDeleter(std::exchange(t_other.m_fnDeleter, nullptr))
{
}

SafeInfoPointer::~SafeInfoPointer()
{
  Reset();
}

SafeInfoPointer& SafeInfoPointer::operator=(SafeInfoPointer&& t_other) noexcept
{
  if (this != &t_other)
  {
    m_pInfo = std::exchange(t_other.m_pInfo, nullptr);
    m_fnDeleter = std::exchange(t_other.m_fnDeleter, nullptr);
  }
  return *this;
}

void SafeInfoPointer::Reset(SafeInfo* t_pInfo, Deleter t_fnDeleter)
{
  // Destroy the previous info object.
  if (m_pInfo)
  {
    m_pInfo->ExecuteCleanupHandlers();
    if (m_fnDeleter)
    {
      m_fnDeleter(m_pInfo);
    }
  }

  m_pInfo = t_pInfo;
  m_fnDeleter = t_fnDeleter;
}

void SafeInfoPointer::Swap(SafeInfoPointer& t_other)
{
  using std::swap;
  swap(m_pInfo, t_other.m_pInfo);
  swap(m_fnDeleter, t_other.m_fnDeleter);
}
}
