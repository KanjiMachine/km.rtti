//!
//! @file   extenders/token.cc
//! @author KanjiMachine
//! @brief  Owner of info extensions.
//!

#include "extenders/token.h"

namespace km::rtti::extenders
{

KM_RTTI_API KM_GLOBAL_SIGNAL(signal_token_removed, (token const* /*t_token*/));

token::token()
{
}

token::~token()
{
	signal_token_removed(this);
}

}
