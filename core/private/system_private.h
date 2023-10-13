//!
//! @file   system_private.h
//! @author KanjiMachine
//! @brief  Shared RTTI implementation details.
//!

#pragma once

#include "assert.h"

namespace km::rtti
{
class registry;
class system;
}

namespace km::rtti::detail_rtti
{

//! @brief The global assert handler.
inline rtti::assert_handler* assert_handler = nullptr;

//! @brief The RTTI system object.
inline rtti::system* system = nullptr;

//! @brief Pointer to the global registry (owned by the RTTI system instance).
inline registry* global_registry = nullptr;

using system_function = void(*)();

//! @brief Inject a pair of functions into the RTTI system startup and shutdown process.
//! @param t_startup_function Function to inject into the RTTI system startup process.
//! @param t_shutdown_function Function to inject into the RTTI system shutdown process.
void inject_into_system_startup_shutdown(system_function t_startup_function, system_function t_shutdown_function);

}
