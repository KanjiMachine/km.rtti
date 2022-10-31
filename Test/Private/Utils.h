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
#include <array>
#include <vector>

namespace km::test
{
}

namespace km::rtti
{
class CvrType;
class Function;
class Object;
class Registry;
class Type;
class Variable;
}

namespace km::rtti::test
{
using namespace km::test;

template<typename ...TTypes>
std::vector<CvrType> typeListToCvrTypeVector(traits::TypeList<TTypes...>);

template<typename ...TTypes>
std::array<CvrType, sizeof...(TTypes)> typeListToCvrTypeArray(traits::TypeList<TTypes...>);

template<typename ...TTypes>
std::array<CvrType, sizeof...(TTypes)> makeCvrTypeArray();

template<typename TContainer, typename TValue>
bool isInContainer(TContainer const& t_container, TValue const& t_value);

template<typename T>
bool areSpansEqual(Span<T> t_left, Span<T> t_right);

template<typename T, std::size_t N>
std::array<Object, N> copyIntoObjectArray(T(&t_array)[N]);

template<typename ...TObjects>
std::array<Object, sizeof...(TObjects)> makeObjectArray(TObjects&& ...t_objects);

void dumpRegistry(Registry const& t_registry);

void dumpType(Type t_type);

void dumpVariable(Variable t_variable);

void dumpFunction(Function t_function);

template<typename TReference>
void dumpData(TReference t_reference);
}

#include "Utils.inl"
