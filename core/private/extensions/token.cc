//!
//! @file   extensions/token.cc
//! @author KanjiMachine
//! @brief  Owner of info extensions.
//!

#include "extensions/token.h"

namespace km::rtti::extensions
{

KM_RTTI_API KM_GLOBAL_SIGNAL(signal_token_removed, (token const* /*t_token*/));

token::token() noexcept
{
}

token::~token()
{
	signal_token_removed(this);
}

}
