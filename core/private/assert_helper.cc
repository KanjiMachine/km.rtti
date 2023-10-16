//!
//! @file   assert_helper.cc
//! @author KanjiMachine
//! @brief  Library assert utilities.
//!

#include "assert_helper.h"

// C++
#include <cstdarg>
#include <cstdlib>
#include <iostream>
#include <string>

// km.common
#include <km/string_view_utils.h>

#include "assert.h"
#include "system_private.h"

namespace km::rtti::detail_rtti
{

void assert(char const* t_file_name, std::size_t t_line_number, char const* t_condition, char const* t_message, ...)
{
	// Format the assert message.
	// Avoid using dynamically allocated memory if possible; this might end up truncating the message, but it shouldn't be too long anyway.
	char message_buffer[1024];
	std::size_t length = 0;
	if (t_message && t_message[0])
	{
		std::va_list args;
		va_start(args, t_message);
		length = std::vsnprintf(message_buffer, sizeof(message_buffer) - 1, t_message, args);
		va_end(args);
	}
	message_buffer[std::min(length, sizeof(message_buffer) - 1)] = '\0';

	// Build the assert info object.
	assert_info const info{
		(t_file_name && t_file_name[0]) ? to_string_view(t_file_name) : "<unknown>"_sv,
		t_line_number,
		(t_condition && t_condition[0]) ? to_string_view(t_condition) : "<unknown>"_sv,
		message_buffer
	};

	rtti::assert_handler* const handler = assert_handler;
	if (handler)
	{
		// Invoke the assert handler.
		handler->assert_callback(info);
	}
	else
	{
		// Output the assert message to the program console.
		std::cerr <<
			"\n[[ BEGIN KM_RTTI_ASSERT ]]\n"
			"\tFile:      " << info.file_name << "\n"
			"\tLine:      " << info.line_number << "\n"
			"\tCondition: " << info.condition << "\n";
		if (!info.message.empty())
		{
			std::cerr <<
				"\tMessage:   " << info.message << "\n";
		}
		std::cerr <<
			"[[ END KM_RTTI_ASSERT ]]\n";
		std::flush(std::cerr);
	}

	// Abort the program.
	std::abort();
}

}
