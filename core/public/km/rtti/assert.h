//!
//! @file   km/rtti/assert.h
//! @author KanjiMachine
//! @brief  Library assert handler.
//!

#pragma once

// C++
#include <cstddef>

// km.common
#include <km/string_view.h>

namespace km::rtti
{

//! @brief Content of an assert message.
struct assert_info
{
	//! @brief The file where the assert occurred.
	const_string_view file_name;
	//! @brief The line number where the assert occurred.
	std::size_t line_number;
	//! @brief The assert condition that evaluated to false.
	const_string_view condition;
	//! @brief Additional message embedded in the assert.
	const_string_view message;
};

//! @brief Custom assert handler interface.
class assert_handler
{
public:
	virtual ~assert_handler() {}

	//! @brief Assert handler callback.
	//! The callback is invoked when an assert is triggered inside KM.RTTI due to logic errors.
	//! Failed asserts are always considered fatal errors from which the RTTI system cannot recover; in such case, the RTTI system must be terminated.
	//! There are a few ways to proceed: invoke a program termination function (e.g. std::exit()), hang the application with a never-ending loop,
	//! (not recommended unless the first option is not available) or throw an exception (it requires the library to be compiled with support for
	//! exceptions). If an exception is thrown, then the application MAY NOT use any function from the RTTI API (excluding destructors) until the system
	//! object has been destroyed. Afterwards, it's possible to re-initialize the system object and use the RTTI API again. The exception-based approach
	//! might not be viable in a multi-threaded application.
	//! If this handler returns to the caller, then std::abort() will be called.
	//! @param t_info Information about the assert that was triggered.
	virtual void assert_callback(assert_info const& t_info) = 0;
};

//! @brief Install a new assert handler.
//! @param t_handler The handler that will replace the current one.
//! @return The handler that was previously installed, or nullptr if no handler was installed.
KM_RTTI_API assert_handler* install_assert_handler(assert_handler* t_handler) noexcept;

}
