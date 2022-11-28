//!
//! @file   SystemPrivate.h
//! @author KanjiMachine
//! @brief  Private include that contains some RTTI implementation details.
//!

#pragma once

namespace km::rtti
{
class Registry;
}

namespace km::rtti::detail_rtti
{
//! @brief Pointer to the global registry (owned by the RTTI system instance).
inline Registry* s_pGlobalRegistry = nullptr;
//! @brief Whether we are currently inside a safe info cleanup handler.
//! This flag disables the templated query functions in the global_registry namespace, which are not safe in such scenario.
inline bool s_isInsideSafeInfoHandler = false;
}
