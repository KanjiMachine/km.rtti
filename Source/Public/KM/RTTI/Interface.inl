//!
//! @file   KM/RTTI/Interface.inl
//! @author KanjiMachine
//! @brief  Typed interface container.
//!

#pragma once

#include "Interface.h"

namespace km::rtti
{
template<typename T>
Interface<T>::Interface() :
  m_object(),
  m_pValue(nullptr)
{
}

template<typename T>
Interface<T>::Interface(Interface const& t_other) :
  m_object(t_other.GetObject()),
  m_pValue(nullptr)
{
  Update();
}

template<typename T>
Interface<T>::Interface(Interface&& t_other) :
  m_object(t_other.Reset()),
  m_pValue(nullptr)
{
  Update();
}

template<typename T>
Interface<T>::Interface(Object const& t_object) :
  m_object(t_object),
  m_pValue(nullptr)
{
  Update();
}

template<typename T>
Interface<T>::Interface(Object&& t_object) :
  m_object(std::move(t_object)),
  m_pValue(nullptr)
{
  Update();
}

template<typename T>
template<typename U>
Interface<T>::Interface(Interface<U> const& t_other) :
  m_object(t_other.GetObject()),
  m_pValue(nullptr)
{
  Update();
}

template<typename T>
template<typename U>
Interface<T>::Interface(Interface<U>&& t_other) :
  m_object(t_other.Reset()),
  m_pValue(nullptr)
{
  Update();
}

template<typename T>
Interface<T>::~Interface()
{
}

template<typename T>
Type Interface<T>::GetType() const
{
  if (m_pValue)
  {
    return m_object.GetType();
  }

  return {};
}

template<typename T>
CvrType Interface<T>::GetCvrType() const
{
  if (m_pValue)
  {
    return m_object.GetCvrType();
  }

  return {};
}

template<typename T>
Object Interface<T>::Reset()
{
  m_pValue = nullptr;
  return std::move(m_object);
}

template<typename T>
Object Interface<T>::Reset(Object const& t_newObject)
{
  Object oldObject = std::exchange(m_object, t_newObject);
  Update();
  return oldObject;
}

template<typename T>
Object Interface<T>::Reset(Object&& t_newObject)
{
  Object oldObject = std::exchange(m_object, std::move(t_newObject));
  Update();
  return oldObject;
}

template<typename T>
Interface<T>& Interface<T>::operator=(Interface const& t_other)
{
  if (this != &t_other)
  {
    Reset(t_other.GetObject());
  }

  return *this;
}

template<typename T>
Interface<T>& Interface<T>::operator=(Interface&& t_other)
{
  if (this != &t_other)
  {
    Reset(t_other.Reset());
  }

  return *this;
}

template<typename T>
Interface<T>& Interface<T>::operator=(Object const& t_object)
{
  Reset(t_object);
  return *this;
}

template<typename T>
Interface<T>& Interface<T>::operator=(Object&& t_object)
{
  Reset(std::move(t_object));
  return *this;
}

template<typename T>
template<typename U>
Interface<T>& Interface<T>::operator=(Interface<U> const& t_other)
{
  Reset(t_other.GetObject());
}

template<typename T>
template<typename U>
Interface<T>& Interface<T>::operator=(Interface<U>&& t_other)
{
  Reset(t_other.Reset());
}

template<typename T>
void Interface<T>::Update()
{
  m_pValue = m_object.Cast<T>();
}
}
