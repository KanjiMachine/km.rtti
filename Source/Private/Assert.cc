//!
//! @file   Assert.cc
//! @author KanjiMachine
//! @brief  Library assert handler.
//!

#include "Assert.h"

#include "SystemPrivate.h"

// C++
#include <utility>

namespace km::rtti
{
IAssertHandler* installAssertHandler(IAssertHandler* t_pNewHandler) noexcept
{
	return std::exchange(detail_rtti::s_pAssertHandler, t_pNewHandler);
}
}
