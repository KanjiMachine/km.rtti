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

namespace km::rtti
{

//! @brief Internal state of the registry class (pImpl idiom).
class registry::state : public signal_receiver
{
public:
	state() :
		m_types(),
		m_variables(),
		m_functions()
	{
		signal_type_removed.connect(*this, &state::on_type_removed);
		signal_variable_removed.connect(*this, &state::on_variable_removed);
		signal_function_removed.connect(*this, &state::on_function_removed);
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

	bool add_type(type t_type)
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
		return true;
	}

	bool remove_type(type t_type)
	{
		auto const it = std::lower_bound(m_types.cbegin(), m_types.cend(), t_type);
		if ((it == m_types.cend()) || (*it != t_type))
		{
			// The type is not in the registry.
			return false;
		}

		m_types.erase(it);
		return true;
	}

	bool add_variable(variable t_variable)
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
		return true;
	}

	bool remove_variable(variable t_variable)
	{
		auto const it = std::lower_bound(m_variables.cbegin(), m_variables.cend(), t_variable);
		if ((it == m_variables.cend()) || (*it != t_variable))
		{
			// The variable is not in the registry.
			return false;
		}

		m_variables.erase(it);
		return true;
	}

	bool add_function(function t_function)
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
		return true;
	}

	bool remove_function(function t_function)
	{
		auto const it = std::lower_bound(m_functions.cbegin(), m_functions.cend(), t_function);
		if ((it == m_functions.cend()) || (*it != t_function))
		{
			// The function is not in the registry.
			return false;
		}

		m_functions.erase(it);
		return true;
	}

	void clear()
	{
		m_functions.clear();
		m_variables.clear();
		m_types.clear();
	}

private:
	//! @brief Check if this is the global registry's state.
	//! @return true if it's the global registry's state; false otherwise.
	bool is_global_registry_state() const noexcept
	{
		return detail_rtti::global_registry && (this == detail_rtti::global_registry->m_state);
	}

	void on_type_removed(type t_type)
	{
		if (!is_global_registry_state())
		{
			remove_type(t_type);
		}
	}

	void on_variable_removed(variable t_variable)
	{
		if (!is_global_registry_state())
		{
			remove_variable(t_variable);
		}
	}

	void on_function_removed(function t_function)
	{
		if (!is_global_registry_state())
		{
			remove_function(t_function);
		}
	}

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
	return m_state->add_type(t_type);
}

bool registry::remove_type(type t_type)
{
	return m_state->remove_type(t_type);
}

bool registry::add_variable(variable t_variable)
{
	return m_state->add_variable(t_variable);
}

bool registry::remove_variable(variable t_variable)
{
	return m_state->remove_variable(t_variable);
}

bool registry::add_function(function t_function)
{
	return m_state->add_function(t_function);
}

bool registry::remove_function(function t_function)
{
	return m_state->remove_function(t_function);
}

void registry::clear()
{
	m_state->clear();
}

}
