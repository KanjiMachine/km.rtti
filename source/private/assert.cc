//!
//! @file   assert.cc
//! @author KanjiMachine
//! @brief  Library assert handler.
//!

#include "assert.h"

#include "system_private.h"

// C++
#include <utility>

namespace km::rtti
{
IAssertHandler* installAssertHandler(IAssertHandler* t_pNewHandler) noexcept
{
	return std::exchange(detail_rtti::s_pAssertHandler, t_pNewHandler);
}
}
