//!
//! \file   external_library.h
//! \author KanjiMachine
//! \brief  km.rtti unit tests external helper library public API.
//!

#pragma once

// km.rtti
#include <km/rtti/function.h>
#include <km/rtti/type.h>
#include <km/rtti/variable.h>

namespace km::test {}

namespace km::rtti::test
{
using namespace km::test;
}

namespace km::rtti::test::external_library
{

KM_RTTI_UNIT_TESTS_EXTERNAL_LIBRARY_API extern int counter;

KM_RTTI_UNIT_TESTS_EXTERNAL_LIBRARY_API float to_float(int t_value);

//! \brief Helper module function that returns the RTTI type identifier for 'int', queried by the helper module itself.
//! \return The RTTI type identifier for 'int'.
KM_RTTI_UNIT_TESTS_EXTERNAL_LIBRARY_API type get_int_type();

//! \brief Helper module function that returns the RTTI variable identifier for the global variable 'counter', queried by the helper module itself.
//! \return The RTTI variable identifier for 'counter'.
KM_RTTI_UNIT_TESTS_EXTERNAL_LIBRARY_API variable get_counter_variable();

//! \brief Helper module function that returns the RTTI function identifier for the global function 'to_float()', queried by the helper module itself.
//! \return The RTTI function identifier for 'to_float()'.
KM_RTTI_UNIT_TESTS_EXTERNAL_LIBRARY_API function get_to_float_function();

//! \brief Helper module function that returns the RTTI function identifier for a private function defined inside the module and not exposed.
//! \details The private function's signature is 'int(float t_value)', and it returns the result of this expression: static_cast<int>(std::ceil(t_value * 2.f / 3.f)).
//! \return The RTTI function identifier for the private function.
KM_RTTI_UNIT_TESTS_EXTERNAL_LIBRARY_API function get_private_function();

}
