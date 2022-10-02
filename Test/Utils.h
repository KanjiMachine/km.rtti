//!
//! @file   Utils.h
//! @author KanjiMachine
//! @brief  Utility functions for unit tests.
//!

#pragma once

// KM.Common
#include <KM/Span.h>
#include <KM/Traits.h>

// C++
#include <vector>

namespace km::test
{
class Logger;
}

namespace km::rtti
{
class CvrType;
class Function;
class Registry;
class Type;
class Variable;
}

namespace km::rtti::test
{
using namespace km::test;

template<typename ...TTypes>
std::vector<CvrType> typeListToCvrTypeVector(traits::TypeList<TTypes...>);

template<typename TContainer, typename TValue>
bool isInContainer(TContainer const& t_container, TValue const& t_value);

template<typename T>
bool areSpansEqual(Span<T> t_left, Span<T> t_right);

void dumpRegistry(Logger& t_logger, Registry const& t_registry);

void dumpType(Logger& t_logger, Type t_type);

void dumpVariable(Logger& t_logger, Variable t_variable);

void dumpFunction(Logger& t_logger, Function t_function);

template<typename TReference>
void dumpData(Logger& t_logger, TReference t_reference);
}

#include "Utils.inl"
