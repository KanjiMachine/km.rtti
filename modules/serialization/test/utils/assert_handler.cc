//!
//! @file   utils/assert_handler.cc
//! @author KanjiMachine
//! @brief  RTTI assert handler.
//!

#include "assert_handler.h"

// C++
#include <stdexcept>

// km.test
#include <km/test/framework.h>

namespace km::rtti::serialization::unit_tests
{

//! @brief Custom exception class thrown by the assert handler.
class assert_handler_exception : public std::runtime_error
{
public:
	assert_handler_exception() :
		std::runtime_error{ "KM_RTTI_ASSERT" }
	{
	}
};

static void _assert_handler(assert_info const& t_info)
{
	// Print the assert's details.
	test::log() << "An assert has been triggered inside km.rtti! Here are the details:";
	test::log() << "  File:      " << t_info.file_name;
	test::log() << "  Line:      " << t_info.line_number;
	test::log() << "  Condition: " << t_info.condition;
	if (!t_info.message.empty())
	{
		test::log() << "  Message:   " << t_info.message;
	}

	// The test is failed.
	throw assert_handler_exception{};
}

assert_handler_scope::assert_handler_scope() :
	m_previous_handler{ install_assert_handler(&_assert_handler) }
{
}

assert_handler_scope::~assert_handler_scope()
{
	install_assert_handler(std::move(m_previous_handler));
}

}
