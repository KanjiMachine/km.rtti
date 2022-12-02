//!
//! @file   KM/RTTI/Registry.h
//! @author KanjiMachine
//! @brief  RTTI registry.
//!

#pragma once

// KM.Common
#include <KM/Span.h>

// C++
#include <iterator>
#include <type_traits>

namespace km::rtti
{
class Function;
class Type;
class Variable;
}

namespace km::rtti
{
//! @brief Collection of RTTI identifiers.
class KM_RTTI_API Registry
{
	class Private;

public:
	Registry();
	~Registry();

	//! @brief Check whether this instance is the global registry or not.
	//! @return true if this is the global registry; false otherwise.
	bool IsGlobalRegistry() const;

	//! @brief Get all the types in this registry.
	//! @return A span containing all the types in this registry.
	Span<Type const> GetTypes() const;

	//! @brief Get all the variables in this registry.
	//! @return A span containing all the variables in this registry.
	Span<Variable const> GetVariables() const;

	//! @brief Get all the functions in this registry.
	//! @return A span containing all the functions in this registry.
	Span<Function const> GetFunctions() const;

	//! @brief Check whether this registry contains a specific type or not.
	//! @param t_type The type to look for.
	//! @return true if the registry contains the type; false otherwise.
	bool ContainsType(Type t_type) const;

	//! @brief Check whether this registry contains a specific variable or not.
	//! @param t_variable The variable to look for.
	//! @return true if the registry contains the variable; false otherwise.
	bool ContainsVariable(Variable t_variable) const;

	//! @brief Check whether this registry contains a specific function or not.
	//! @param t_function The function to look for.
	//! @return true if the registry contains the function; false otherwise.
	bool ContainsFunction(Function t_function) const;

	//! @brief Add a type to this registry.
	//! @param t_type The type to add.
	//! @return true if added; false otherwise.
	bool AddType(Type t_type);

	//! @brief Remove a type from this registry.
	//! @param t_type The type to remove.
	//! @return true if removed; false otherwise.
	bool RemoveType(Type t_type);

	//! @brief Add a variable to this registry.
	//! @param t_variable The variable to add.
	//! @return true if added; false otherwise.
	bool AddVariable(Variable t_variable);

	//! @brief Remove a variable from this registry.
	//! @param t_variable The variable to remove.
	//! @return true if removed; false otherwise.
	bool RemoveVariable(Variable t_variable);

	//! @brief Add a function to this registry.
	//! @param t_function The function to add.
	//! @return true if added; false otherwise.
	bool AddFunction(Function t_function);

	//! @brief Remove a function from this registry.
	//! @param t_function The function to remove.
	//! @return true if removed; false otherwise.
	bool RemoveFunction(Function t_function);

	//! @brief Clear this registry.
	void Clear();

private:
	Private* m_pPrivate;
};
}
