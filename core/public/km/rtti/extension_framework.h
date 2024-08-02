//!
//! \file   km/rtti/extension_framework.h
//! \author KanjiMachine
//! \brief  Info extension framework for C++ types/variables/functions.
//!

#pragma once

// km.common
#include <km/macro_utils.h>

#include "extensions/formal_argument_info_extender.h"
#include "extensions/cpp_function_info_extender.h"
#include "extensions/cpp_type_info_extender.h"
#include "extensions/cpp_variable_info_extender.h"
#include "extensions/function_info_extender.h"
#include "extensions/token.h"
#include "extensions/type_info_extender.h"
#include "extensions/variable_info_extender.h"

//! \brief Extend the info for a C++ type.
//! \details Use it like this:
//! \code{.cpp}
//!   KM_RTTI_EXTEND_CPP_TYPE(my_type, t_extender)
//!   {
//!     // t_extender is an object of type km::rtti::extensions::cpp_type_info_extender<my_type>.
//!     // Use its methods to add information about the type.
//!   }
//! \endcode
//! \param T_TYPE The C++ type whose info will be extended.
//! \param T_EXTENDER_ARG_NAME Name of the extender function argument that will be referenced in the function block below the macro.
#define KM_RTTI_EXTEND_CPP_TYPE(T_TYPE, T_EXTENDER_ARG_NAME) KM_RTTI_EXTEND_CPP_TYPE_(__COUNTER__, T_TYPE, T_EXTENDER_ARG_NAME)

//! \brief Extend the info for a C++ non-member variable.
//! \details Use it like this:
//! \code{.cpp}
//!   KM_RTTI_EXTEND_CPP_VARIABLE(my_global_variable, t_extender)
//!   {
//!     // t_extender is an object of type km::rtti::extensions::cpp_variable_info_extender<std::addressof(my_global_variable)>.
//!     // Use its methods to add information about the variable.
//!   }
//! \endcode
//! \param T_VARIABLE The C++ non-member variable whose info will be extended.
//! \param T_EXTENDER_ARG_NAME Name of the extender function argument that will be referenced in the function block below the macro.
#define KM_RTTI_EXTEND_CPP_VARIABLE(T_VARIABLE, T_EXTENDER_ARG_NAME) KM_RTTI_EXTEND_CPP_VARIABLE_(__COUNTER__, T_VARIABLE, T_EXTENDER_ARG_NAME)

//! \brief Extend the info for a C++ non-member function.
//! \details Use it like this:
//! \code{.cpp}
//!   KM_RTTI_EXTEND_CPP_FUNCTION(my_global_function, t_extender)
//!   {
//!     // t_extender is an object of type km::rtti::extensions::cpp_function_info_extender<std::addressof(my_global_function)>.
//!     // Use its methods to add information about the function.
//!   }
//! \endcode
//! \param T_FUNCTION The C++ non-member function whose info will be extended.
//! \param T_EXTENDER_ARG_NAME Name of the extender function argument that will be referenced in the function block below the macro.
#define KM_RTTI_EXTEND_CPP_FUNCTION(T_FUNCTION, T_EXTENDER_ARG_NAME) KM_RTTI_EXTEND_CPP_FUNCTION_(__COUNTER__, T_FUNCTION, T_EXTENDER_ARG_NAME)

namespace km::rtti::this_module
{
//! \brief Get the extension token associated to the current binary module.
//! \details If this function is called from different shared object modules (DLLs/DSOs), then it will return different objects.
//! \return The extension token for this binary module.
KM_MODULE_LOCAL inline extensions::token const& get_token() noexcept;
}

#include "extension_framework.inl"
