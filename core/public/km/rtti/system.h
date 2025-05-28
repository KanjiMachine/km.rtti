//!
//! \file   km/rtti/system.h
//! \author KanjiMachine
//! \brief  RTTI system and global registry API.
//!

#pragma once

#include "function.h"
#include "registry.h"
#include "type.h"
#include "variable.h"

// km.common
#include <km/macro_utils.h>
#include <km/span.h>
#include <km/traits.h>

// C++
#include <memory>

namespace km::rtti
{

//! \brief RTTI system class.
//! \details A single instance of this class must be created at the beginning of program execution
//! in order to initialize the RTTI system. It's recommended to create such object on the
//! stack inside the main() function.
//! \warning All the RTTI functionalities MUST be used only when the RTTI system is ready
//! (that is, between the creation and destruction of the system object).
class system
{
	KM_NO_COPY(system)

	struct _state;

public:
	//! \brief Initialize the RTTI system.
	KM_RTTI_API system();
	KM_RTTI_API system(system&&) noexcept;

	//! \brief Shutdown the RTTI system.
	KM_RTTI_API ~system();

	KM_RTTI_API system& operator=(system&&) noexcept;

private:
	std::unique_ptr<_state> m_state;
};

//! \brief Check whether the RTTI system has been initialized (that is, a system object has been created and it's still alive).
//! \return true if the system is initialized, false otherwise.
KM_RTTI_API bool is_system_ready();

//! \brief Namespace that provides operations on the global RTTI registry.
namespace global_registry
{

//! \brief Get the global RTTI registry.
//! \return The global registry.
KM_RTTI_API registry const& get();

//! \brief Query all the types in the global RTTI registry.
//! \return A span of all the registered types.
KM_RTTI_API span<type const> get_types();

//! \brief Query all the variables in the global RTTI registry.
//! \return A span of all the registered global variables.
KM_RTTI_API span<variable const> get_variables();

//! \brief Query all the functions in the global RTTI registry.
//! \return A span of all the registered global functions.
KM_RTTI_API span<function const> get_functions();

//! \brief Get an RTTI type identifier for a specific type.
//! \tparam T The type.
//! \return An RTTI identifier for T.
template<typename T>
static type query_type();

//! \brief Get an RTTI cvr-type identifier for a specific type.
//! \tparam T The type.
//! \return An RTTI identifier for T.
template<typename T>
static cvr_type query_cvr_type();

//! \brief Get an RTTI variable identifier for a specific global variable.
//! \tparam V The address of the variable to get.
//! \return An RTTI identifier for V.
template<auto V, std::enable_if_t<is_object_pointer_v<std::remove_reference_t<decltype(V)>>>* = nullptr>
static variable query_variable();

//! \brief Get an RTTI function identifier for a specific global function.
//! \tparam F The address of the function to get.
//! \return An RTTI identifier for F.
template<auto F, std::enable_if_t<is_function_pointer_v<std::remove_reference_t<decltype(F)>>>* = nullptr>
static function query_function();

}

using global_registry::query_type;
using global_registry::query_cvr_type;
using global_registry::query_variable;
using global_registry::query_function;

}

#include "system.inl"
