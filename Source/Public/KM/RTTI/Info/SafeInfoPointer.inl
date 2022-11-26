//!
//! @file   KM/RTTI/Info/SafeInfoPointer.inl
//! @author KanjiMachine
//! @brief  Pointer to SafeInfo objects.
//!

#pragma once

#include "SafeInfoPointer.h"

namespace km::rtti::info
{
template<typename TInfo, typename>
void SafeInfoPointer::Assign(InfoPointer<TInfo>&& t_other)
{
  operator=(std::move(t_other));
}

template<typename TInfo>
InfoPointer<TInfo>::InfoPointer() :
  SafeInfoPointer()
{
}

template<typename TInfo>
InfoPointer<TInfo>::InfoPointer(TInfo* t_pInfo) :
  SafeInfoPointer(t_pInfo, &Deleter)
{
}

template<typename TInfo>
template<typename ...TArgs>
InfoPointer<TInfo>::InfoPointer(std::in_place_t, TArgs&& ...t_args) :
  SafeInfoPointer(new TInfo(std::forward<TArgs>(t_args)...), &Deleter)
{
}

template<typename TInfo>
InfoPointer<TInfo>::InfoPointer(InfoPointer&& t_other) :
  SafeInfoPointer(std::move(static_cast<SafeInfoPointer&>(t_other)))
{
}

template<typename TInfo>
InfoPointer<TInfo>::~InfoPointer()
{
}

template<typename TInfo>
InfoPointer<TInfo>& InfoPointer<TInfo>::operator=(InfoPointer&& t_other)
{
  SafeInfoPointer::operator=(std::move(t_other));
  return *this;
}

template<typename TInfo>
template<typename UInfo, typename>
void InfoPointer<TInfo>::Assign(InfoPointer<UInfo>&& t_other)
{
  SafeInfoPointer::operator=(std::move(t_other));
}

template<typename TInfo>
void InfoPointer<TInfo>::Swap(InfoPointer& t_other)
{
  SafeInfoPointer::Swap(t_other);
}

template<typename TInfo>
void InfoPointer<TInfo>::Deleter(SafeInfo* pInfo)
{
  delete static_cast<TInfo*>(pInfo);
}

inline void swap(SafeInfoPointer& t_left, SafeInfoPointer& t_right)
{
  t_left.Swap(t_right);
}

template<typename TInfo>
void swap(InfoPointer<TInfo>& t_left, InfoPointer<TInfo>& t_right)
{
  t_left.Swap(t_right);
}
}
