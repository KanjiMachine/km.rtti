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

void dumpRegistry(Registry const& t_registry);

void dumpType(Type t_type);

void dumpVariable(Variable t_variable);

void dumpFunction(Function t_function);

template<typename TReference>
void dumpData(TReference t_reference);
}

#include "Utils.inl"
