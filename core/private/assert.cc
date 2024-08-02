//!
//! \file   assert.cc
//! \author KanjiMachine
//! \brief  Library assert functions.
//!

#include "assert.h"

// C++
#include <cstdarg>
#include <cstdio>
#include <cstdlib>
#include <iostream>
#include <memory>
#include <string>
#include <utility>

// km.common
#include <km/string_view_utils.h>

namespace km::rtti
{

namespace detail_assert
{

//! \brief Size of the static message buffer used by the assert failure function.
//! \details Messages longer than this value will use a dynamically allocated buffer.
static constexpr std::size_t static_message_buffer_max_length = 1024u;

//! \brief The installed assert handler.
static rtti::assert_handler handler{};

//! \brief Call the installed assert handler.
//! \details If no handler is installed, then print the assert message to stderr.
//! \param t_file_name The assert file name.
//! \param t_line_number The assert line number.
//! \param t_condition The assert condition.
//! \param t_message The assert message.
static void call_handler(const_string_view t_file_name, std::size_t t_line_number, const_string_view t_condition, bool t_is_noexcept_context, const_string_view t_message)
{
	if (handler)
	{
		// Invoke the installed handler.
		handler({
			t_file_name,
			t_line_number,
			t_condition,
			t_message,
			t_is_noexcept_context
		});
	}
	else
	{
		// Output the assert message to the console.
		std::clog <<
			"\n[[ BEGIN KM_RTTI_ASSERT ]]\n"
			"\tFile:      " << t_file_name << "\n"
			"\tLine:      " << t_line_number << "\n"
			"\tCondition: " << t_condition << "\n";
		if (!t_message.empty())
		{
			std::clog <<
				"\tMessage:   " << t_message << "\n";
		}
		std::clog <<
			"[[ END KM_RTTI_ASSERT ]]" << std::endl;
	}
}

}

assert_handler install_assert_handler(assert_handler t_handler) noexcept
{
	return std::exchange(detail_assert::handler, t_handler);
}

void _assert(char const* t_file_name, std::size_t t_line_number, char const* t_condition, bool t_is_noexcept_context, char const* t_message, ...)
{
	try
	{
		const_string_view file_name = to_string_view(t_file_name);
		if (file_name.is_empty())
		{
			file_name = "<unknown>"_sv;
		}

		const_string_view condition = to_string_view(t_condition);
		if (condition.is_empty())
		{
			condition = "<unknown>"_sv;
		}

		std::size_t message_length = 0;
		if (t_message)
		{
			std::va_list args;
			va_start(args, t_message);
			message_length = static_cast<std::size_t>(std::max(std::vsnprintf(nullptr, 0, t_message, args), 0));
			va_end(args);
		}

		if (message_length > 0)
		{
			if (message_length < detail_assert::static_message_buffer_max_length)
			{
				// Use static buffer.
				char message_buffer[detail_assert::static_message_buffer_max_length];
				std::va_list args;
				va_start(args, t_message);
				std::vsnprintf(message_buffer, message_length + 1, t_message, args);
				va_end(args);
				detail_assert::call_handler(file_name, t_line_number, condition, t_is_noexcept_context, { message_buffer, message_length });
			}
			else
			{
				// Use dynamic buffer.
				auto const message_buffer = std::make_unique<char[]>(message_length + 1);
				std::va_list args;
				va_start(args, t_message);
				std::vsnprintf(message_buffer.get(), message_length + 1, t_message, args);
				va_end(args);
				detail_assert::call_handler(file_name, t_line_number, condition, t_is_noexcept_context, { message_buffer.get(), message_length });
			}
		}
		else
		{
			// No message.
			detail_assert::call_handler(file_name, t_line_number, condition, t_is_noexcept_context, {});
		}
	}
	catch (...)
	{
		if (!t_is_noexcept_context)
		{
			// It's safe to re-throw the exception.
			throw;
		}
	}

	// The handler returned. Abort the program.
	std::abort();
}

}
