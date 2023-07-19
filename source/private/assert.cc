//!
//! @file   assert.cc
//! @author KanjiMachine
//! @brief  Library assert handler.
//!

#include "assert.h"

// C++
#include <utility>

#include "system_private.h"

namespace km::rtti
{

assert_handler* install_assert_handler(assert_handler* t_handler) noexcept
{
	return std::exchange(detail_rtti::assert_handler, t_handler);
}

}
