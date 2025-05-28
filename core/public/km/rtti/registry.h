//!
//! \file   km/rtti/registry.h
//! \author KanjiMachine
//! \brief  Dynamic and safe collection of RTTI identifiers (types, variables and functions).
//!

#pragma once

// km.common
#include <km/macro_utils.h>
#include <km/span.h>

// C++
#include <memory>

namespace km::rtti
{
class function;
class type;
class variable;
}

namespace km::rtti
{

//! \brief Dynamic and safe collection of RTTI identifiers (types, variables and functions).
//! \details Identifiers are automatically removed from a RTTI registry when the corresponding info
//! object is destroyed. RTTI registries are movable, but a moved-from registry is generally not
//! safe to use; the only operations allowed are 'clear()' (which brings the registry back to a
//! valid state) and the destructor.
class registry
{
	KM_NO_COPY(registry)

	class _state;

public:
	//! \brief Create an empty registry.
	KM_RTTI_API explicit registry();
	KM_RTTI_API registry(registry&&) noexcept;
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
	//! \details This operation is safe even on a moved-from registry, which is brought to a valid
	//! known state.
	KM_RTTI_API void clear();

	KM_RTTI_API registry& operator=(registry&&) noexcept;

private:
	std::unique_ptr<_state> m_state;
};

//! \brief Dynamic and safe collection of RTTI type identifiers.
//! \details This class is a smaller version of 'registry' that stores only RTTI types.
//! Identifiers are automatically removed from a RTTI type registry when the corresponding type info
//! is destroyed. RTTI type registries are movable, but a moved-from registry is generally not safe
//! to use; the only operations allowed are 'clear()' (which brings the registry back to a valid
//! state) and the destructor.
class type_registry
{
	KM_NO_COPY(type_registry)

	class _state;

public:
	//! \brief Create an empty type registry.
	KM_RTTI_API explicit type_registry();
	KM_RTTI_API type_registry(type_registry&&) noexcept;
	KM_RTTI_API ~type_registry();

	//! \brief Get all the types in this registry.
	//! \return A span containing all the types in this registry.
	KM_RTTI_API span<type const> get_types() const;

	//! \brief Check whether this registry contains a specific type or not.
	//! \param t_type The type to look for.
	//! \return true if the registry contains the type; false otherwise.
	KM_RTTI_API bool has_type(type t_type) const;

	//! \brief Add a type to this registry.
	//! \param t_type The type to add.
	//! \return true if added; false otherwise.
	KM_RTTI_API bool add_type(type t_type);

	//! \brief Remove a type from this registry.
	//! \param t_type The type to remove.
	//! \return true if removed; false otherwise.
	KM_RTTI_API bool remove_type(type t_type);

	//! \brief Clear this registry.
	//! \details This operation is safe even on a moved-from registry, which is brought to a valid
	//! known state.
	KM_RTTI_API void clear();

	KM_RTTI_API type_registry& operator=(type_registry&&) noexcept;

private:
	std::unique_ptr<_state> m_state;
};

}
