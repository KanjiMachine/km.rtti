//!
//! @file   assert_helper.h
//! @author KanjiMachine
//! @brief  Library assert utilities.
//!

#pragma once

// C++
#include <cstddef>

#define KM_RTTI_ASSERT(T_CONDITION, ...) \
	do \
	{ \
		if (!(T_CONDITION)) \
		{ \
			km::rtti::detail_rtti::assert(__FILE__, __LINE__, #T_CONDITION, ##__VA_ARGS__); \
		} \
	} \
	while (false)

namespace km::rtti::detail_rtti
{
//! @brief Assert a logic error.
//! This method does not return to the caller.
//! @param t_szFileName Name of the file where the assert was triggered.
//! @param t_lineNumber Number of the line where the assert was triggered.
//! @param t_szCondition Assert condition that evaluated to false, as string.
//! @param t_szMessage Additional message bundled with the assert; it can contain printf() format specifiers.
//! @param ... Format arguments.
[[noreturn]]
void assert(char const* t_szFileName, std::size_t t_lineNumber, char const* t_szCondition, char const* t_szMessage = nullptr, ...);
}
