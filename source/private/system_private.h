//!
//! @file   system_private.h
//! @author KanjiMachine
//! @brief  Private include that contains some RTTI implementation details.
//!

#pragma once

#include "assert.h"

namespace km::rtti
{
class Registry;
class System;
}

namespace km::rtti::detail_rtti
{
//! @brief The global assert handler.
inline IAssertHandler* s_pAssertHandler = nullptr;
//! @brief The RTTI system object.
inline System* s_pSystem = nullptr;
//! @brief Pointer to the global registry (owned by the RTTI system instance).
inline Registry* s_pGlobalRegistry = nullptr;
//! @brief Whether we are currently inside an info cleanup handler.
//! This flag disables the templated query functions in the global_registry namespace, which are not safe in such scenario.
inline bool s_isInsideInfoCleanupHandler = false;
}
