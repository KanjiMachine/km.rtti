//!
//! \file   km/rtti/assert.h
//! \author KanjiMachine
//! \brief  Library assert functions.
//!

#pragma once

// C++
#include <cstddef>
#include <functional>

// km.common
#include <km/string_view.h>

//! \brief Assert a condition.
//! \details If the condition fails, then an assert failure is triggered and execution of the current code is interrupted.
//! \warning The internal assert function is allowed to throw; do not use this macro in a noexcept context.
//! \sa KM_RTTI_ASSERT_NOEXCEPT.
//! \param T_CONDITION The condition to assert; it must be an expression contextually convertible to bool.
//! \param ... Optional message to embed with the assert; it's a format string followed by its parameters.
#define KM_RTTI_ASSERT(T_CONDITION, ...) KM_RTTI_ASSERT_(T_CONDITION, false, ##__VA_ARGS__)

//! \brief Assert a condition in a noexcept context.
//! \details If the condition fails, then an assert failure is triggered and execution of the current code is interrupted.
//! \sa KM_RTTI_ASSERT.
//! \param T_CONDITION The condition to assert; it must be an expression contextually convertible to bool.
//! \param ... Optional message to embed with the assert; it's a format string followed by its parameters.
#define KM_RTTI_ASSERT_NOEXCEPT(T_CONDITION, ...) KM_RTTI_ASSERT_(T_CONDITION, true, ##__VA_ARGS__)

#define KM_RTTI_ASSERT_(T_CONDITION, T_IS_NOEXCEPT_CONTEXT, ...) \
	do \
	{ \
		if (!static_cast<bool>(T_CONDITION)) \
		{ \
			::km::rtti::_assert(__FILE__, __LINE__, #T_CONDITION, T_IS_NOEXCEPT_CONTEXT, ##__VA_ARGS__); \
		} \
	} \
	while (false)

namespace km::rtti
{

//! \brief Description of an assert failure.
struct assert_info
{
	//! \brief Name of the file containing the assert statement that failed.
	const_string_view file_name;
	//! \brief Line number of the assert statement that failed.
	std::size_t line_number;
	//! \brief String representing the assert's condition.
	const_string_view condition;
	//! \brief Optional message embedded within the assert statement.
	const_string_view message;
	//! \brief If true, then the assert was triggered in a noexcept context.
	//! \details If the assert handler throws an exception, then the exception won't be propagated outside the assert's scope, and the program will be terminated immediately (via 'std::abort()').
	bool is_noexcept_assert;
};

//! \brief Signature of an assert handler.
//! \details The installed assert handler is invoked when an assert (via 'KM_RTTI_ASSERT()' or 'KM_RTTI_ASSERT_NOEXCEPT()') fails the condition check.
//! A failed assert is a fatal error, and the asserting code will not resume its execution; the RTTI library will remain in an invalid state until the RTTI system is shut down.
//! An assert handler can proceed in 3 different ways:
//! - Immediate program termination (e.g. 'std::abort()', 'std::exit()');
//! - Endless loop;
//! - Throw an exception (library code doesn't use them, so it goes through) and resume execution somewhere in user code.
//! If the exception approach is chosen, then the RTTI system cannot be used until it's re-initialized by shutting down the existing RTTI system, then creating a new one.
//! However, keep in mind that the exception approach is not always viable because asserts might be triggered in a noexcept context as well (e.g. destructors).
//! If the assert handler returns to the caller, or it throws an exception while in a noexcept context, then the library will call 'std::abort()'.
//! \param t_info Information about the assert that was triggered.
using assert_handler = std::function<void(assert_info const& t_info)>;

//! \brief Install a new assert handler.
//! \param t_handler The handler that will replace the current one.
//! \return The handler that was previously installed; an invalid handler if no handler was installed.
KM_RTTI_API assert_handler install_assert_handler(assert_handler t_handler) noexcept;

//! \brief Trigger an assert failure.
//! \details This function does not return to the caller.
//! \warning Do not invoke this function directly; please use 'KM_RTTI_ASSERT()' or 'KM_RTTI_ASSERT_NOEXCEPT()'.
//! \param t_file_name Name of the file containing the assert statement that failed.
//! \param t_line_number Line number of the assert statement that failed.
//! \param t_condition Textual representation of the condition that evaluated to false.
//! \param t_is_noexcept_context If true, then the assert is triggered in a noexcept context.
//! \param t_message Additional message bundled with the assert, as format string.
//! \param ... Format string arguments.
[[noreturn]] KM_RTTI_API void _assert(char const* t_file_name, std::size_t t_line_number, char const* t_condition, bool t_is_noexcept_context, char const* t_message = nullptr, ...);

}
