//!
//! @file   KM/RTTI/Info/SafeInfoPointer.h
//! @author KanjiMachine
//! @brief  Pointer to SafeInfo objects.
//!

#pragma once

// C++
#include <utility>

namespace km::rtti::info
{
class SafeInfo;
template<typename TInfo> class InfoPointer;
}

namespace km::rtti::info
{
//! @brief Pointer class for managing SafeInfo objects.
class KM_RTTI_API SafeInfoPointer
{
public:
  using Deleter = void(*)(SafeInfo*);

public:
  SafeInfoPointer();
  SafeInfoPointer(SafeInfo* t_pInfo, Deleter t_fnDeleter);
  SafeInfoPointer(SafeInfoPointer const&) = delete;
  SafeInfoPointer(SafeInfoPointer&&) noexcept;
  ~SafeInfoPointer();

  SafeInfoPointer& operator=(SafeInfoPointer const&) = delete;
  SafeInfoPointer& operator=(SafeInfoPointer&&) noexcept;

  SafeInfo* Get() const { return m_pInfo; }

  void Reset() { Reset(nullptr, nullptr); }
  void Reset(SafeInfo* t_pInfo, Deleter t_fnDeleter);

  //! @brief Move-assign a typed info pointer.
  template<typename TInfo, typename = std::enable_if_t<std::is_base_of_v<SafeInfo, TInfo>>>
  void Assign(InfoPointer<TInfo>&& t_other);

  void Swap(SafeInfoPointer& t_other);

  SafeInfo* operator->() const { return Get(); }
  SafeInfo& operator*()  const { return *Get(); }

  explicit operator bool() const { return (m_pInfo != nullptr); }

private:
  SafeInfo* m_pInfo;
  Deleter   m_fnDeleter;
};

//! @brief Typed safe info pointer.
template<typename TInfo>
class InfoPointer : private SafeInfoPointer
{
  static_assert(std::is_base_of_v<SafeInfo, TInfo>, "TInfo must be SafeInfo or derive from it.");

  friend class SafeInfoPointer;

  template<typename UInfo>
  friend class InfoPointer;

public:
  InfoPointer();
  InfoPointer(TInfo* t_pInfo);
  template<typename ...TArgs>
  InfoPointer(std::in_place_t, TArgs&& ...t_args);

  InfoPointer(InfoPointer const&) = delete;
  InfoPointer(InfoPointer&&);
  ~InfoPointer();

  InfoPointer& operator=(InfoPointer const&) = delete;
  InfoPointer& operator=(InfoPointer&&);

  TInfo* Get() const { return static_cast<TInfo*>(SafeInfoPointer::Get()); }

  void Reset() { SafeInfoPointer::Reset(); }

  //! @brief Move-assign a pointer with a different type, as long as the other type is TInfo or a class derived from it.
  template<typename UInfo, typename = std::enable_if_t<std::is_base_of_v<TInfo, UInfo>>>
  void Assign(InfoPointer<UInfo>&& t_other);

  void Swap(InfoPointer& t_other);

  TInfo* operator->() const { return Get(); }
  TInfo& operator*()  const { return *Get(); }

  using SafeInfoPointer::operator bool;

private:
  static void Deleter(SafeInfo* pInfo);
};

void swap(SafeInfoPointer& t_left, SafeInfoPointer& t_right);

template<typename TInfo>
void swap(InfoPointer<TInfo>& t_left, InfoPointer<TInfo>& t_right);
}

#include "SafeInfoPointer.inl"
