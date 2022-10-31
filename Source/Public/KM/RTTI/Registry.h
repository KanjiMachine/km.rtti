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
class KM_RTTI_API Registry
{
	struct Private;

public:
	Registry();
	~Registry();

	Span<Type const>     GetTypes() const;
	Span<Variable const> GetVariables() const;
	Span<Function const> GetFunctions() const;

	void AddType(Type t_type);
	void RemoveType(Type t_type);

	void AddVariable(Variable t_variable);
	void RemoveVariable(Variable t_variable);

	void AddFunction(Function t_function);
	void RemoveFunction(Function t_function);

	void Clear();

private:
	Private* m_pPrivate;
};
}
