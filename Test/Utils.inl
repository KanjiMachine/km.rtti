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

// C++
#include <string_view>
#include <type_traits>

namespace km::rtti::test
{
template<typename ...Types>
std::vector<CvrType> typeListToCvrTypeVector(traits::TypeList<Types...>)
{
  return { queryCvrType<Types>()... };
}

template<typename TContainer, typename TValue>
bool isInContainer(const TContainer& t_container, const TValue& t_value)
{
  return std::find(t_container.cbegin(), t_container.cend(), t_value) != t_container.cend();
}

template<typename T>
bool areSpansEqual(std::span<T> t_left, std::span<T> t_right)
{
  if (t_left.size() != t_right.size())
  {
    return false;
  }

  for (size_t i = 0; i < t_left.size(); ++i)
  {
    if (t_left[i] != t_right[i])
    {
      return false;
    }
  }

  return true;
}

template<typename TReference>
void dumpData(Logger& t_logger, TReference t_reference)
{
  const std::string_view label = default_data::Label::Get(t_reference);
  const std::string_view description = default_data::Description::Get(t_reference);
  const Uuid             persistentId = default_data::PersistentId::Get(t_reference);

  if (!label.empty() || !description.empty() || (persistentId != Uuid::Nil()))
  {
    t_logger.Log("Additional data:");

    const Logger::IndentScope dataScope(t_logger);
    if (!label.empty())
    {
      t_logger.Log() << "Label: '" << label << "'";
    }
    if (!description.empty())
    {
      t_logger.Log() << "Description: " << description;
    }
    if (persistentId != Uuid::Nil())
    {
      t_logger.Log() << "Persistent ID: " << persistentId.ToString();
    }
  }
}
}
