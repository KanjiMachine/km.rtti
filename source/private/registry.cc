//!
//! @file   registry.cc
//! @author KanjiMachine
//! @brief  RTTI registry.
//!

#include "registry.h"

// C++
#include <algorithm>
#include <vector>

// km.common
#include <km/span_utils.h>

#include "assert_helper.h"
#include "function.h"
#include "system_private.h"
#include "type.h"
#include "variable.h"
#include "info/basic_info.h"
#include "info/function_info.h"
#include "info/type_info.h"
#include "info/variable_info.h"

namespace km::rtti
{

//! @brief Internal state of the registry class (pImpl idiom).
class registry::state : private info::cleanup_handler
{
public:
	state() :
		m_types(),
		m_variables(),
		m_functions()
	{
	}

	~state()
	{
		KM_RTTI_ASSERT(m_types.empty() && m_variables.empty() && m_functions.empty(), "The registry is not empty, and it's not possible to clear it at this point because we don't know if its the global registry or not.");
	}

	std::vector<type> const& get_types() const
	{
		return m_types;
	}

	std::vector<variable> const& get_variables() const
	{
		return m_variables;
	}

	std::vector<function> const& get_functions() const
	{
		return m_functions;
	}

	bool has_type(type t_type) const
	{
		auto const it = std::lower_bound(m_types.cbegin(), m_types.cend(), t_type);
		return (it != m_types.cend()) && (*it == t_type);
	}

	bool has_variable(variable t_variable) const
	{
		auto const it = std::lower_bound(m_variables.cbegin(), m_variables.cend(), t_variable);
		return (it != m_variables.cend()) && (*it == t_variable);
	}

	bool has_function(function t_function) const
	{
		auto const it = std::lower_bound(m_functions.cbegin(), m_functions.cend(), t_function);
		return (it != m_functions.cend()) && (*it == t_function);
	}

	bool add_type(type t_type, bool t_add_cleanup_handler)
	{
		if (!t_type.is_valid())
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
		if (t_add_cleanup_handler)
		{
			t_type.m_info->add_cleanup_handler(*this);
		}
		return true;
	}

	bool remove_type(type t_type, bool t_remove_cleanup_handler)
	{
		auto const it = std::lower_bound(m_types.cbegin(), m_types.cend(), t_type);
		if ((it == m_types.cend()) || (*it != t_type))
		{
			// The type is not in the registry.
			return false;
		}

		if (t_remove_cleanup_handler)
		{
			KM_RTTI_ASSERT(it->m_info, "Found an invalid type identifier in the registry!");
			it->m_info->remove_cleanup_handler(*this);
		}
		m_types.erase(it);
		return true;
	}

	bool add_variable(variable t_variable, bool t_add_cleanup_handler)
	{
		if (!t_variable.is_valid())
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
		if (t_add_cleanup_handler)
		{
			t_variable.m_info->add_cleanup_handler(*this);
		}
		return true;
	}

	bool remove_variable(variable t_variable, bool t_remove_cleanup_handler)
	{
		auto const it = std::lower_bound(m_variables.cbegin(), m_variables.cend(), t_variable);
		if ((it == m_variables.cend()) || (*it != t_variable))
		{
			// The variable is not in the registry.
			return false;
		}

		if (t_remove_cleanup_handler)
		{
			KM_RTTI_ASSERT(it->m_info, "Found an invalid variable identifier in the registry!");
			it->m_info->remove_cleanup_handler(*this);
		}
		m_variables.erase(it);
		return true;
	}

	bool add_function(function t_function, bool t_add_cleanup_handler)
	{
		if (!t_function.is_valid())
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
		if (t_add_cleanup_handler)
		{
			t_function.m_info->add_cleanup_handler(*this);
		}
		return true;
	}

	bool remove_function(function t_function, bool t_remove_cleanup_handler)
	{
		auto const it = std::lower_bound(m_functions.cbegin(), m_functions.cend(), t_function);
		if ((it == m_functions.cend()) || (*it != t_function))
		{
			// The function is not in the registry.
			return false;
		}

		if (t_remove_cleanup_handler)
		{
			KM_RTTI_ASSERT(it->m_info, "Found an invalid function identifier in the registry!");
			it->m_info->remove_cleanup_handler(*this);
		}
		m_functions.erase(it);
		return true;
	}

	void clear(bool t_remove_cleanup_handlers)
	{
		if (t_remove_cleanup_handlers)
		{
			for (type type : m_types)
			{
				KM_RTTI_ASSERT(type.m_info, "Found an invalid type identifier in the registry!");
				type.m_info->remove_cleanup_handler(*this);
			}
			for (variable variable : m_variables)
			{
				KM_RTTI_ASSERT(variable.m_info, "Found an invalid variable identifier in the registry!");
				variable.m_info->remove_cleanup_handler(*this);
			}
			for (function function : m_functions)
			{
				KM_RTTI_ASSERT(function.m_info, "Found an invalid function identifier in the registry!");
				function.m_info->remove_cleanup_handler(*this);
			}
		}

		m_functions.clear();
		m_variables.clear();
		m_types.clear();
	}

private:
	// cleanup_handler
	virtual void info_cleanup_callback(info::basic_info& t_info) override
	{
		switch (t_info.get_info_category())
		{
		case info::info_category::type:
			remove_type({ static_cast<info::type_info*>(&t_info) }, false);
			break;

		case info::info_category::variable:
			remove_variable({ static_cast<info::variable_info*>(&t_info) }, false);
			break;

		case info::info_category::function:
			remove_function({ static_cast<info::function_info*>(&t_info) }, false);
			break;

		default:
			KM_RTTI_ASSERT(false, "Info object belongs to unexpected info category '%zu'.", std::size_t(t_info.get_info_category()));
			break;
		}
	}
	// ~cleanup_handler

private:
	std::vector<type> m_types;
	std::vector<variable> m_variables;
	std::vector<function> m_functions;
};

registry::registry() :
	m_state{ new state }
{
}

registry::~registry()
{
	clear();
	delete m_state;
}

bool registry::is_global_registry() const
{
	return this == detail_rtti::global_registry;
}

span<type const> registry::get_types() const
{
	return to_span(m_state->get_types());
}

span<variable const> registry::get_variables() const
{
	return to_span(m_state->get_variables());
}

span<function const> registry::get_functions() const
{
	return to_span(m_state->get_functions());
}

bool registry::has_type(type t_type) const
{
	return m_state->has_type(t_type);
}

bool registry::has_variable(variable t_variable) const
{
	return m_state->has_variable(t_variable);
}

bool registry::has_function(function t_function) const
{
	return m_state->has_function(t_function);
}

bool registry::add_type(type t_type)
{
	return m_state->add_type(t_type, !is_global_registry());
}

bool registry::remove_type(type t_type)
{
	return m_state->remove_type(t_type, !is_global_registry());
}

bool registry::add_variable(variable t_variable)
{
	return m_state->add_variable(t_variable, !is_global_registry());
}

bool registry::remove_variable(variable t_variable)
{
	return m_state->remove_variable(t_variable, !is_global_registry());
}

bool registry::add_function(function t_function)
{
	return m_state->add_function(t_function, !is_global_registry());
}

bool registry::remove_function(function t_function)
{
	return m_state->remove_function(t_function, !is_global_registry());
}

void registry::clear()
{
	m_state->clear(!is_global_registry());
}

}
