//!
//! \file   system_private.h
//! \author KanjiMachine
//! \brief  Shared RTTI implementation details.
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

//! \brief RTTI system instance opaque handle.
//! \details This handle is used only to test the initialization of the RTTI system. There should
//! NEVER be any attempt to dereference it.
inline void const* system_instance = nullptr;

//! \brief Pointer to the global registry (owned by the RTTI system instance).
inline registry* global_registry_instance = nullptr;

using system_function = void(*)();

//! \brief Inject a pair of functions into the RTTI system startup and shutdown process.
//! \param t_startup_function Function to inject into the RTTI system startup process.
//! \param t_shutdown_function Function to inject into the RTTI system shutdown process.
void inject_into_system_startup_shutdown(system_function t_startup_function, system_function t_shutdown_function);

}
