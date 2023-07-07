//!
//! @file   km/rtti/system.h
//! @author KanjiMachine
//! @brief  RTTI system and global registry API.
//!

#pragma once

#include "function.h"
#include "registry.h"
#include "type.h"
#include "variable.h"

// KM.Common
#include <KM/Span.h>
#include <KM/Traits.h>

namespace km::rtti
{
struct IAssertHandler;
}

namespace km::rtti
{
//! @brief RTTI system class.
//! A single instance of this class must be created at the beginning of program execution
//! in order to initialize the RTTI system. It's recommended to create such object on the
//! stack inside the main() function.
//! @note All the RTTI functionalities MUST be used only when the RTTI system is ready
//! (that is, between the creation and destruction of the System object).
class KM_RTTI_API System
{
	struct Private;

public:
	//! @brief Create the RTTI system instance.
	System();
	~System();

private:
	Private* m_pPrivate;
};

//! @brief Check whether the RTTI system has been initialized (that is, a System object has been created and it's still alive).
//! @return true if the system is initialized, false otherwise.
KM_RTTI_API bool isSystemReady();

//! @brief Namespace that provides operations on the global type registry.
namespace global_registry
{
//! @brief Get the global type registry.
//! @return The global registry.
KM_RTTI_API Registry const& get();

//! @brief Query all the types in the global registry.
//! @return A span of all the registered types.
KM_RTTI_API Span<Type const> getTypes();

//! @brief Query all the variables in the global registry.
//! @return A span of all the registered global variables.
KM_RTTI_API Span<Variable const> getVariables();

//! @brief Query all the functions in the global registry.
//! @return A span of all the registered global functions.
KM_RTTI_API Span<Function const> getFunctions();

//! @brief Get the type object for a specific type.
//! @return The requested type.
template<typename T>
static Type queryType();

//! @brief Get the cvr-qualified type object for a specific type.
//! @return The requested cvr-qualified type.
template<typename T>
static CvrType queryCvrType();

//! @brief Get the variable object for a specific global variable.
//! @return The requested variable.
template<auto PVariable, typename = std::enable_if_t<traits::kIsVariablePointerType<std::remove_reference_t<decltype(PVariable)>>>>
static Variable queryVariable();

//! @brief Get the function object for a specific global function.
//! @return The requested function.
template<auto PFunction, typename = std::enable_if_t<traits::kIsFunctionPointerType<std::remove_reference_t<decltype(PFunction)>>>>
static Function queryFunction();
}

using global_registry::queryType;
using global_registry::queryCvrType;
using global_registry::queryVariable;
using global_registry::queryFunction;
}

#include "System.inl"
