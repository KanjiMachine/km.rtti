//!
//! \file   registry.cc
//! \author KanjiMachine
//! \brief  Dynamic collection of RTTI identifiers (types, variables and functions).
//!

#include "registry.h"

#include "assert.h"
#include "function.h"
#include "system_private.h"
#include "type.h"
#include "variable.h"

// km.common
#include <km/span_utils.h>

// C++
#include <algorithm>
#include <vector>

namespace km::rtti
{

namespace _registry
{

//! \brief RTTI registry implementation for a single identifier type.
template<typename Identifier>
class impl
{
public:
	span<Identifier const> get() const
	{
		return to_const_span(m_identifiers);
	}

	bool has(Identifier t_identifier) const
	{
		auto const it = std::lower_bound(m_identifiers.cbegin(), m_identifiers.cend(), t_identifier);
		return (it != m_identifiers.cend()) && (*it == t_identifier);
	}

	bool add(Identifier t_identifier)
	{
		if (!t_identifier.is_valid())
		{
			// Invalid identifiers cannot be added.
			return false;
		}
		auto const it = std::lower_bound(m_identifiers.cbegin(), m_identifiers.cend(), t_identifier);
		if (it != m_identifiers.cend() && (*it == t_identifier))
		{
			// The identifier is already in the registry.
			return false;
		}
		// Insert the identifier into the sorted vector.
		m_identifiers.insert(it, t_identifier);
		return true;
	}

	bool remove(Identifier t_identifier)
	{
		auto const it = std::lower_bound(m_identifiers.cbegin(), m_identifiers.cend(), t_identifier);
		if ((it == m_identifiers.cend()) || (*it != t_identifier))
		{
			// The identifier is not in the registry.
			return false;
		}
		m_identifiers.erase(it);
		return true;
	}

	void clear()
	{
		m_identifiers.clear();
	}

private:
	std::vector<Identifier> m_identifiers;
};

}

//! \brief RTTI registry internal state.
class registry::_state :
	public signal_receiver,
	public _registry::impl<type>,
	public _registry::impl<variable>,
	public _registry::impl<function>
{
	using _types = _registry::impl<type>;
	using _variables = _registry::impl<variable>;
	using _functions = _registry::impl<function>;

public:
	explicit _state()
	{
		signal_type_removed.connect(*this, &_state::on_type_removed);
		signal_variable_removed.connect(*this, &_state::on_variable_removed);
		signal_function_removed.connect(*this, &_state::on_function_removed);
	}

	_types& types() noexcept { return *this; }
	_types const& types() const noexcept { return *this; }
	_variables& variables() noexcept { return *this; }
	_variables const& variables() const noexcept { return *this; }
	_functions& functions() noexcept { return *this; }
	_functions const& functions() const noexcept { return *this; }

	void clear()
	{
		types().clear();
		variables().clear();
		functions().clear();
	}

private:
	//! \brief Check if this is the global registry's state.
	//! \return true if it's the global registry's state; false otherwise.
	bool is_global_registry_state() const noexcept
	{
		return detail_rtti::global_registry_instance &&
			(this == detail_rtti::global_registry_instance->m_state.get());
	}

	void on_type_removed(type t_type)
	{
		if (!is_global_registry_state())
		{
			types().remove(t_type);
		}
	}

	void on_variable_removed(variable t_variable)
	{
		if (!is_global_registry_state())
		{
			variables().remove(t_variable);
		}
	}

	void on_function_removed(function t_function)
	{
		if (!is_global_registry_state())
		{
			functions().remove(t_function);
		}
	}
};

registry::registry() :
	m_state{ std::make_unique<_state>() }
{
}

registry::registry(registry&&) noexcept = default;
registry::~registry() = default;

bool registry::is_global_registry() const
{
	return this == detail_rtti::global_registry_instance;
}

span<type const> registry::get_types() const
{
	return m_state->types().get();
}

span<variable const> registry::get_variables() const
{
	return m_state->variables().get();
}

span<function const> registry::get_functions() const
{
	return m_state->functions().get();
}

bool registry::has_type(type t_type) const
{
	return m_state->types().has(t_type);
}

bool registry::has_variable(variable t_variable) const
{
	return m_state->variables().has(t_variable);
}

bool registry::has_function(function t_function) const
{
	return m_state->functions().has(t_function);
}

bool registry::add_type(type t_type)
{
	return m_state->types().add(t_type);
}

bool registry::remove_type(type t_type)
{
	return m_state->types().remove(t_type);
}

bool registry::add_variable(variable t_variable)
{
	return m_state->variables().add(t_variable);
}

bool registry::remove_variable(variable t_variable)
{
	return m_state->variables().remove(t_variable);
}

bool registry::add_function(function t_function)
{
	return m_state->functions().add(t_function);
}

bool registry::remove_function(function t_function)
{
	return m_state->functions().remove(t_function);
}

void registry::clear()
{
	if (m_state)
	{
		m_state->clear();
	}
	else
	{
		m_state = std::make_unique<_state>();
	}
}

registry& registry::operator=(registry&&) noexcept = default;

//! \brief RTTI type registry internal state.
class type_registry::_state : public signal_receiver, public _registry::impl<type>
{
	KM_NO_COPY_NO_MOVE(_state)

public:
	explicit _state()
	{
		signal_type_removed.connect(*this, &_state::remove);
	}

	~_state() = default;
};

type_registry::type_registry() :
	m_state{ std::make_unique<_state>() }
{
}

type_registry::type_registry(type_registry&&) noexcept = default;
type_registry::~type_registry() = default;

span<type const> type_registry::get_types() const
{
	return m_state->get();
}

bool type_registry::has_type(type t_type) const
{
	return m_state->has(t_type);
}

bool type_registry::add_type(type t_type)
{
	return m_state->add(t_type);
}

bool type_registry::remove_type(type t_type)
{
	return m_state->remove(t_type);
}

void type_registry::clear()
{
	if (m_state)
	{
		m_state->clear();
	}
	else
	{
		// Re-create the missing internal state.
		m_state = std::make_unique<_state>();
	}
}

type_registry& type_registry::operator=(type_registry&&) noexcept = default;

}
