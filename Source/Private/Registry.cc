//!
//! @file   Registry.cc
//! @author KanjiMachine
//! @brief  RTTI registry.
//!

#include "Registry.h"

#include "Function.h"
#include "Type.h"
#include "Variable.h"

// C++
#include <algorithm>
#include <vector>

namespace km::rtti
{
//! @brief Internal state of the Registry class (pImpl idiom).
struct Registry::Private
{
	std::vector<Type>     types;
	std::vector<Variable> variables;
	std::vector<Function> functions;
};

Registry::Registry() :
	m_pPrivate(new Private)
{
}

Registry::~Registry()
{
	delete m_pPrivate;
}

Span<Type const> Registry::GetTypes() const
{
	return { (m_pPrivate->types.empty() ? nullptr : &m_pPrivate->types.front()), m_pPrivate->types.size() };
}

Span<Variable const> Registry::GetVariables() const
{
	return { (m_pPrivate->variables.empty() ? nullptr : &m_pPrivate->variables.front()), m_pPrivate->variables.size() };
}

Span<Function const> Registry::GetFunctions() const
{
	return { (m_pPrivate->functions.empty() ? nullptr : &m_pPrivate->functions.front()), m_pPrivate->functions.size() };
}

void Registry::AddType(Type t_type)
{
	if (std::find(m_pPrivate->types.cbegin(), m_pPrivate->types.cend(), t_type) == m_pPrivate->types.cend())
	{
		m_pPrivate->types.push_back(t_type);
	}
}

void Registry::RemoveType(Type t_type)
{
	std::erase(m_pPrivate->types, t_type);
}

void Registry::AddVariable(Variable t_variable)
{
	if (std::find(m_pPrivate->variables.cbegin(), m_pPrivate->variables.cend(), t_variable) == m_pPrivate->variables.cend())
	{
		m_pPrivate->variables.push_back(t_variable);
	}
}

void Registry::RemoveVariable(Variable t_variable)
{
	std::erase(m_pPrivate->variables, t_variable);
}

void Registry::AddFunction(Function t_function)
{
	if (std::find(m_pPrivate->functions.cbegin(), m_pPrivate->functions.cend(), t_function) == m_pPrivate->functions.cend())
	{
		m_pPrivate->functions.push_back(t_function);
	}
}

void Registry::RemoveFunction(Function t_function)
{
	std::erase(m_pPrivate->functions, t_function);
}

void Registry::Clear()
{
	m_pPrivate->functions.clear();
	m_pPrivate->variables.clear();
	m_pPrivate->types.clear();
}
}
