//!
//! @file   Utils.inl
//! @author KanjiMachine
//! @brief  Utility functions for unit tests.
//!

#pragma once

#include "Utils.h"

// KM.Common
#include <KM/Uuid.h>

// KM.RTTI
#include <KM/RTTI/DefaultData.h>
#include <KM/RTTI/Object.h>
#include <KM/RTTI/System.h>

// KM.Test
#include <KM/Test/LogDevice.h>
#include <KM/Test/Test.h>

// C++
#include <string_view>
#include <type_traits>

namespace km::rtti::test
{
template<typename ...TTypes>
std::vector<CvrType> typeListToCvrTypeVector(traits::TypeList<TTypes...>)
{
  return { queryCvrType<TTypes>()... };
}

template<typename TContainer, typename TValue>
bool isInContainer(TContainer const& t_container, TValue const& t_value)
{
  return std::find(t_container.cbegin(), t_container.cend(), t_value) != t_container.cend();
}

template<typename T>
bool areSpansEqual(Span<T> t_left, Span<T> t_right)
{
  if (t_left.size() != t_right.size())
  {
    return false;
  }

  for (std::size_t i = 0; i < t_left.size(); ++i)
  {
    if (t_left[i] != t_right[i])
    {
      return false;
    }
  }

  return true;
}

template<typename TReference>
void dumpData(TReference t_reference)
{
  std::string_view const label        = default_data::Label::Get(t_reference);
  std::string_view const description  = default_data::Description::Get(t_reference);
  Uuid const             persistentId = default_data::PersistentId::Get(t_reference);

  if (!label.empty() || !description.empty() || (persistentId != Uuid::Nil()))
  {
    log("Additional data:");

    LogIndent const dataScope;
    if (!label.empty())
    {
      log() << "Label: '" << label << "'";
    }
    if (!description.empty())
    {
      log() << "Description: " << description;
    }
    if (persistentId != Uuid::Nil())
    {
      log() << "Persistent ID: " << persistentId.ToString();
    }
  }
}
}
