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

//! @brief Whether we are currently inside an info cleanup handler.
//! This flag disables the templated query functions in the global_registry namespace, which are not safe in such scenario.
inline bool is_inside_info_cleanup_handler = false;

}
