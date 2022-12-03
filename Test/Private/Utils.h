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
struct IAssertHandler;
}

namespace km::rtti::test
{
using namespace km::test;

//! @brief RAII class that installs a custom assert handler.
//! The assert handler will throw an exception, which will cause the current test to fail.
//! The old handler is restored on destruction.
class ScopedAssertHandler
{
public:
	ScopedAssertHandler();
	~ScopedAssertHandler();

private:
	IAssertHandler* m_pPreviousHandler;
};

//! @brief Check if the current exception has been thrown by the assert handler (that is, an assert has been triggered).
//! Call this function inside the catch clause.
//! @return true if the exception comes from the assert handler, false otherwise.
bool isAssertException();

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
