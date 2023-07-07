//!
//! @file   registry.cc
//! @author KanjiMachine
//! @brief  RTTI registry.
//!

#include "registry.h"

#include "assert_helper.h"
#include "function.h"
#include "system_private.h"
#include "type.h"
#include "variable.h"
#include "info/basic_info.h"
#include "info/function_info.h"
#include "info/type_info.h"
#include "info/variable_info.h"

// KM.Common
#include <KM/SpanUtils.h>

// C++
#include <algorithm>
#include <vector>

namespace km::rtti
{
//! @brief Internal state of the Registry class (pImpl idiom).
class Registry::Private : private info::ICleanupHandler
{
public:
	Private() :
		m_types(),
		m_variables(),
		m_functions()
	{
	}

	~Private()
	{
		KM_RTTI_ASSERT(m_types.empty() && m_variables.empty() && m_functions.empty(), "The registry is not empty, and it's not possible to clear it at this point because we don't know if its the global registry or not.");
	}

	std::vector<Type> const& GetTypes() const
	{
		return m_types;
	}

	std::vector<Variable> const& GetVariables() const
	{
		return m_variables;
	}

	std::vector<Function> const& GetFunctions() const
	{
		return m_functions;
	}

	bool ContainsType(Type t_type) const
	{
		auto const it = std::lower_bound(m_types.cbegin(), m_types.cend(), t_type);
		return (it != m_types.cend()) && (*it == t_type);
	}

	bool ContainsVariable(Variable t_variable) const
	{
		auto const it = std::lower_bound(m_variables.cbegin(), m_variables.cend(), t_variable);
		return (it != m_variables.cend()) && (*it == t_variable);
	}

	bool ContainsFunction(Function t_function) const
	{
		auto const it = std::lower_bound(m_functions.cbegin(), m_functions.cend(), t_function);
		return (it != m_functions.cend()) && (*it == t_function);
	}

	bool AddType(Type t_type, bool t_addCleanupHandler)
	{
		if (!t_type.IsValid())
		{
			// Invalid types cannot be added.
			return false;
		}

		auto const it = std::lower_bound(m_types.cbegin(), m_types.cend(), t_type);
		if (it != m_types.cend() && (*it == t_type))
		{
			// The type is already in the registry.
			return false;
		}

		// Insert the type into the sorted vector.
		m_types.insert(it, t_type);
		if (t_addCleanupHandler)
		{
			t_type.m_pInfo->AddCleanupHandler(*this);
		}
		return true;
	}

	bool RemoveType(Type t_type, bool t_removeCleanupHandler)
	{
		auto const it = std::lower_bound(m_types.cbegin(), m_types.cend(), t_type);
		if ((it == m_types.cend()) || (*it != t_type))
		{
			// The type is not in the registry.
			return false;
		}

		if (t_removeCleanupHandler)
		{
			KM_RTTI_ASSERT(it->m_pInfo, "Found an invalid type identifier in the registry!");
			it->m_pInfo->RemoveCleanupHandler(*this);
		}
		m_types.erase(it);
		return true;
	}

	bool AddVariable(Variable t_variable, bool t_addCleanupHandler)
	{
		if (!t_variable.IsValid())
		{
			// Invalid variables cannot be added.
			return false;
		}

		auto const it = std::lower_bound(m_variables.cbegin(), m_variables.cend(), t_variable);
		if (it != m_variables.cend() && (*it == t_variable))
		{
			// The variable is already in the registry.
			return false;
		}

		// Insert the variable into the sorted vector.
		m_variables.insert(it, t_variable);
		if (t_addCleanupHandler)
		{
			t_variable.m_pInfo->AddCleanupHandler(*this);
		}
		return true;
	}

	bool RemoveVariable(Variable t_variable, bool t_removeCleanupHandler)
	{
		auto const it = std::lower_bound(m_variables.cbegin(), m_variables.cend(), t_variable);
		if ((it == m_variables.cend()) || (*it != t_variable))
		{
			// The variable is not in the registry.
			return false;
		}

		if (t_removeCleanupHandler)
		{
			KM_RTTI_ASSERT(it->m_pInfo, "Found an invalid variable identifier in the registry!");
			it->m_pInfo->RemoveCleanupHandler(*this);
		}
		m_variables.erase(it);
		return true;
	}

	bool AddFunction(Function t_function, bool t_addCleanupHandler)
	{
		if (!t_function.IsValid())
		{
			// Invalid functions cannot be added.
			return false;
		}

		auto const it = std::lower_bound(m_functions.cbegin(), m_functions.cend(), t_function);
		if (it != m_functions.cend() && (*it == t_function))
		{
			// The function is already in the registry.
			return false;
		}

		// Insert the function into the sorted vector.
		m_functions.insert(it, t_function);
		if (t_addCleanupHandler)
		{
			t_function.m_pInfo->AddCleanupHandler(*this);
		}
		return true;
	}

	bool RemoveFunction(Function t_function, bool t_removeCleanupHandler)
	{
		auto const it = std::lower_bound(m_functions.cbegin(), m_functions.cend(), t_function);
		if ((it == m_functions.cend()) || (*it != t_function))
		{
			// The function is not in the registry.
			return false;
		}

		if (t_removeCleanupHandler)
		{
			KM_RTTI_ASSERT(it->m_pInfo, "Found an invalid function identifier in the registry!");
			it->m_pInfo->RemoveCleanupHandler(*this);
		}
		m_functions.erase(it);
		return true;
	}

	void Clear(bool t_removeCleanupHandlers)
	{
		if (t_removeCleanupHandlers)
		{
			for (Type type : m_types)
			{
				KM_RTTI_ASSERT(type.m_pInfo, "Found an invalid type identifier in the registry!");
				type.m_pInfo->RemoveCleanupHandler(*this);
			}
			for (Variable variable : m_variables)
			{
				KM_RTTI_ASSERT(variable.m_pInfo, "Found an invalid variable identifier in the registry!");
				variable.m_pInfo->RemoveCleanupHandler(*this);
			}
			for (Function function : m_functions)
			{
				KM_RTTI_ASSERT(function.m_pInfo, "Found an invalid function identifier in the registry!");
				function.m_pInfo->RemoveCleanupHandler(*this);
			}
		}

		m_functions.clear();
		m_variables.clear();
		m_types.clear();
	}

private:
	// info::ICleanupHandler
	virtual void InfoCleanupCallback(info::BaseInfo& t_info) override
	{
		switch (t_info.GetInfoCategory())
		{
		case info::EInfoCategory::Type:
			RemoveType({ static_cast<info::TypeInfo*>(&t_info) }, false);
			break;

		case info::EInfoCategory::Variable:
			RemoveVariable({ static_cast<info::VariableInfo*>(&t_info) }, false);
			break;

		case info::EInfoCategory::Function:
			RemoveFunction({ static_cast<info::FunctionInfo*>(&t_info) }, false);
			break;

		default:
			KM_RTTI_ASSERT(false, "Info object belongs to unexpected info category '%zu'.", std::size_t(t_info.GetInfoCategory()));
			break;
		}
	}
	// ~info::ICleanupHandler

private:
	std::vector<Type>     m_types;
	std::vector<Variable> m_variables;
	std::vector<Function> m_functions;
};

Registry::Registry() :
	m_pPrivate(new Private)
{
}

Registry::~Registry()
{
	Clear();
	delete m_pPrivate;
}

bool Registry::IsGlobalRegistry() const
{
	return this == detail_rtti::s_pGlobalRegistry;
}

Span<Type const> Registry::GetTypes() const
{
	return toSpan(m_pPrivate->GetTypes());
}

Span<Variable const> Registry::GetVariables() const
{
	return toSpan(m_pPrivate->GetVariables());
}

Span<Function const> Registry::GetFunctions() const
{
	return toSpan(m_pPrivate->GetFunctions());
}

bool Registry::ContainsType(Type t_type) const
{
	return m_pPrivate->ContainsType(t_type);
}

bool Registry::ContainsVariable(Variable t_variable) const
{
	return m_pPrivate->ContainsVariable(t_variable);
}

bool Registry::ContainsFunction(Function t_function) const
{
	return m_pPrivate->ContainsFunction(t_function);
}

bool Registry::AddType(Type t_type)
{
	return m_pPrivate->AddType(t_type, !IsGlobalRegistry());
}

bool Registry::RemoveType(Type t_type)
{
	return m_pPrivate->RemoveType(t_type, !IsGlobalRegistry());
}

bool Registry::AddVariable(Variable t_variable)
{
	return m_pPrivate->AddVariable(t_variable, !IsGlobalRegistry());
}

bool Registry::RemoveVariable(Variable t_variable)
{
	return m_pPrivate->RemoveVariable(t_variable, !IsGlobalRegistry());
}

bool Registry::AddFunction(Function t_function)
{
	return m_pPrivate->AddFunction(t_function, !IsGlobalRegistry());
}

bool Registry::RemoveFunction(Function t_function)
{
	return m_pPrivate->RemoveFunction(t_function, !IsGlobalRegistry());
}

void Registry::Clear()
{
	m_pPrivate->Clear(!IsGlobalRegistry());
}
}
