//!
//! @file   km/rtti/system.h
//! @author KanjiMachine
//! @brief  RTTI system and global registry API.
//!

#pragma once

// km.common
#include <km/span.h>
#include <km/traits.h>

#include "function.h"
#include "registry.h"
#include "type.h"
#include "variable.h"

namespace km::rtti
{
class assert_handler;
}

namespace km::rtti
{

//! @brief RTTI system class.
//! A single instance of this class must be created at the beginning of program execution
//! in order to initialize the RTTI system. It's recommended to create such object on the
//! stack inside the main() function.
//! @note All the RTTI functionalities MUST be used only when the RTTI system is ready
//! (that is, between the creation and destruction of the system object).
class KM_RTTI_API system
{
	struct state;

public:
	//! @brief create the RTTI system instance.
	system();
	~system();

private:
	state* m_state;
};

//! @brief Check whether the RTTI system has been initialized (that is, a system object has been created and it's still alive).
//! @return true if the system is initialized, false otherwise.
KM_RTTI_API bool is_system_ready();

//! @brief Namespace that provides operations on the global RTTI registry.
namespace global_registry
{

//! @brief Get the global RTTI registry.
//! @return The global registry.
KM_RTTI_API registry const& get();

//! @brief Query all the types in the global registry.
//! @return A span of all the registered types.
KM_RTTI_API span<type const> get_types();

//! @brief Query all the variables in the global registry.
//! @return A span of all the registered global variables.
KM_RTTI_API span<variable const> get_variables();

//! @brief Query all the functions in the global registry.
//! @return A span of all the registered global functions.
KM_RTTI_API span<function const> get_functions();

//! @brief Get the type object for a specific type.
//! @tparam T The type.
//! @return The RTTI identifier for the type.
template<typename T>
static type query_type();

//! @brief Get the cvr-qualified type object for a specific type.
//! @tparam T The type.
//! @return The RTTI identifier for the cvr-qualified type.
template<typename T>
static cvr_type query_cvr_type();

//! @brief Get the variable object for a specific global variable.
//! @tparam V The address of the variable to get.
//! @return The RTTI identifier for the variable.
template<auto V, typename = std::enable_if_t<traits::is_object_pointer_v<std::remove_reference_t<decltype(V)>>>>
static variable query_variable();

//! @brief Get the function object for a specific global function.
//! @tparam F The address of the function to get.
//! @return The RTTI identifier for the function.
template<auto F, typename = std::enable_if_t<traits::is_function_pointer_v<std::remove_reference_t<decltype(F)>>>>
static function query_function();

}

using global_registry::query_type;
using global_registry::query_cvr_type;
using global_registry::query_variable;
using global_registry::query_function;

}

#include "system.inl"
