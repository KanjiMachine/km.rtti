//!
//! @file   assert_helper.cc
//! @author KanjiMachine
//! @brief  Library assert utilities.
//!

#include "assert_helper.h"

#include "assert.h"
#include "system_private.h"

// C++
#include <cstdarg>
#include <cstdlib>
#include <iostream>
#include <string>

namespace km::rtti::detail_rtti
{
void assert(char const* t_szFileName, std::size_t t_lineNumber, char const* t_szCondition, char const* t_szMessage, ...)
{
	// Format the assert message.
	// Avoid using dynamically allocated memory if possible; this might end up truncating the message, but it shouldn't be too long anyway.
	char messageBuffer[1024];
	std::size_t length = 0;
	if (t_szMessage && t_szMessage[0])
	{
		std::va_list args;
		va_start(args, t_szMessage);
		length = std::vsnprintf(messageBuffer, sizeof(messageBuffer) - 1, t_szMessage, args);
		va_end(args);
	}
	messageBuffer[std::min(length, sizeof(messageBuffer) - 1)] = '\0';

	// Build the assert info object.
	AssertInfo const info{
		(t_szFileName && t_szFileName[0]) ? t_szFileName : "<unknown>",
		t_lineNumber,
		(t_szCondition && t_szCondition[0]) ? t_szCondition : "<unknown>",
		messageBuffer
	};

	IAssertHandler* const pHandler = s_pAssertHandler;
	if (pHandler)
	{
		// Invoke the assert handler.
		pHandler->AssertCallback(info);
	}
	else
	{
		// Output the assert message to the program console.
		std::cerr <<
			"\n[[ BEGIN KM_RTTI_ASSERT ]]\n"
			"\tFile:      " << info.fileName   << "\n"
			"\tLine:      " << info.lineNumber << "\n"
			"\tCondition: " << info.condition  << "\n";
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
