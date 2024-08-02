//!
//! \file   km/rtti/extensions/cpp_data.h
//! \author KanjiMachine
//! \brief  Data definition helpers specifically for C++ types/variables/functions.
//!

#pragma once

// km.common
#include <km/traits.h>

namespace km::rtti::extensions
{

//! \brief Special tag type that provides the type being extended as argument to a RTTI data type's constructor.
//! \details If an argument of this type is used as first argument of the RTTI data type's constructor, then the extender
//! passes the information automatically when 'cpp_type_info_extender::add_data()' is called.
//! \tparam T The type managed by the extender.
template<typename T, typename = std::enable_if_t<traits::is_unqualified_v<T>>>
struct implicit_type_argument_tag {};

//! \brief Special tag type that provides the variable being extended as argument to a RTTI data type's constructor.
//! \details If an argument of this type is used as first argument of the RTTI data type's constructor, then the extender
//! passes the information automatically when 'cpp_variable_info_extender::add_data()' is called.
//! \tparam V The variable managed by the extender.
template<auto V, typename = std::enable_if_t<traits::is_object_pointer_v<std::remove_reference_t<decltype(V)>>>>
struct implicit_variable_argument_tag {};

//! \brief Special tag type that provides the function being extended as argument to a RTTI data type's constructor.
//! \details If an argument of this type is used as first argument of the RTTI data type's constructor, then the extender
//! passes the information automatically when 'cpp_function_info_extender::add_data()' is called.
//! \tparam F The function managed by the extender.
template<auto F, typename = std::enable_if_t<traits::is_function_pointer_v<std::remove_reference_t<decltype(F)>>>>
struct implicit_function_argument_tag {};

}
