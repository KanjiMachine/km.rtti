//!
//! \file   utils/assert_handler.h
//! \author KanjiMachine
//! \brief  RTTI assert handler.
//!

// km.rtti
#include <km/rtti/assert.h>

namespace km::rtti::serialization::unit_tests
{

//! \brief RAII class that installs a custom RTTI assert handler.
//! \details The assert handler will throw an exception, which will cause the current test to fail.
//! The previous handler (if present) is restored on destruction.
class assert_handler_scope
{
public:
	assert_handler_scope();
	~assert_handler_scope();

private:
	assert_handler m_previous_handler;
};

}
