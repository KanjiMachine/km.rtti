//!
//! \file   km/rtti/registry.h
//! \author KanjiMachine
//! \brief  RTTI registry.
//!

#pragma once

// C++
#include <iterator>
#include <type_traits>

// km.common
#include <km/span.h>

namespace km::rtti
{
class function;
class type;
class variable;
}

namespace km::rtti
{

//! \brief Dynamic collection of RTTI identifiers (types, variables and functions).
//! \details A RTTI registry doesn't store invalid identifiers; if an identifier is invalidated (because the corresponding info object is deleted),
//! then it's automatically removed from the registry.
class registry
{
	class state;

public:
	//! \brief Create an empty registry.
	KM_RTTI_API registry();

	KM_RTTI_API ~registry();

	//! \brief Check whether this is the global registry or not.
	//! \return true if this is the global registry; false otherwise.
	KM_RTTI_API bool is_global_registry() const;

	//! \brief Get all the types in this registry.
	//! \return A span containing all the types in this registry.
	KM_RTTI_API span<type const> get_types() const;

	//! \brief Get all the variables in this registry.
	//! \return A span containing all the variables in this registry.
	KM_RTTI_API span<variable const> get_variables() const;

	//! \brief Get all the functions in this registry.
	//! \return A span containing all the functions in this registry.
	KM_RTTI_API span<function const> get_functions() const;

	//! \brief Check whether this registry contains a specific type or not.
	//! \param t_type The type to look for.
	//! \return true if the registry contains the type; false otherwise.
	KM_RTTI_API bool has_type(type t_type) const;

	//! \brief Check whether this registry contains a specific variable or not.
	//! \param t_variable The variable to look for.
	//! \return true if the registry contains the variable; false otherwise.
	KM_RTTI_API bool has_variable(variable t_variable) const;

	//! \brief Check whether this registry contains a specific function or not.
	//! \param t_function The function to look for.
	//! \return true if the registry contains the function; false otherwise.
	KM_RTTI_API bool has_function(function t_function) const;

	//! \brief Add a type to this registry.
	//! \param t_type The type to add.
	//! \return true if added; false otherwise.
	KM_RTTI_API bool add_type(type t_type);

	//! \brief Remove a type from this registry.
	//! \param t_type The type to remove.
	//! \return true if removed; false otherwise.
	KM_RTTI_API bool remove_type(type t_type);

	//! \brief Add a variable to this registry.
	//! \param t_variable The variable to add.
	//! \return true if added; false otherwise.
	KM_RTTI_API bool add_variable(variable t_variable);

	//! \brief Remove a variable from this registry.
	//! \param t_variable The variable to remove.
	//! \return true if removed; false otherwise.
	KM_RTTI_API bool remove_variable(variable t_variable);

	//! \brief Add a function to this registry.
	//! \param t_function The function to add.
	//! \return true if added; false otherwise.
	KM_RTTI_API bool add_function(function t_function);

	//! \brief Remove a function from this registry.
	//! \param t_function The function to remove.
	//! \return true if removed; false otherwise.
	KM_RTTI_API bool remove_function(function t_function);

	//! \brief Clear this registry.
	KM_RTTI_API void clear();

private:
	state* m_state;
};

}
