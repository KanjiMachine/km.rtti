//!
//! @file   assert_helper.h
//! @author KanjiMachine
//! @brief  Library assert utilities.
//!

#pragma once

// C++
#include <cstddef>

//! @brief Assert a logic error.
//! This macro automatically includes source information in the call to km::rtti::detail_rtti::assert().
//! @param T_CONDITION The condition to assert.
//! @param ... Optional message to embed with the assert; it's a format string followed by its parameters.
#define KM_RTTI_ASSERT(T_CONDITION, ...) \
	do \
	{ \
		if (!(T_CONDITION)) \
		{ \
			::km::rtti::detail_rtti::assert(__FILE__, __LINE__, #T_CONDITION, ##__VA_ARGS__); \
		} \
	} \
	while (false)

namespace km::rtti::detail_rtti
{

//! @brief Assert a logic error.
//! This method does not return to the caller.
//! @param t_file_name Name of the file where the assert was triggered.
//! @param t_line_number Number of the line where the assert was triggered.
//! @param t_condition Assert condition that evaluated to false, as string.
//! @param t_message Additional message bundled with the assert; it can contain printf() format specifiers.
//! @param ... Format arguments.
[[noreturn]] void assert(char const* t_file_name, std::size_t t_line_number, char const* t_condition, char const* t_message = nullptr, ...);

}
