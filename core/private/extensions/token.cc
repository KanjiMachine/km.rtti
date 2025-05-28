//!
//! \file   extensions/token.cc
//! \author KanjiMachine
//! \brief  Owner of info extensions.
//!

#include "extensions/token.h"

namespace km::rtti::extensions
{

namespace _token
{

static signal<token const* /*t_token*/> signal_removed;

}

KM_RTTI_API signal_sink<token const* /*t_token*/> signal_token_removed = _token::signal_removed.sink();

token::token() noexcept
{
}

token::~token()
{
	_token::signal_removed(this);
}

}
