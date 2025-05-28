//!
//! \file   km/rtti/extensions/token.h
//! \author KanjiMachine
//! \brief  Owner of info extensions.
//!

#pragma once

// km.common
#include <km/macro_utils.h>
#include <km/signal.h>

namespace km::rtti::extensions
{

//! \brief Owner of info extensions.
//! \details An extension token takes ownership of extensions that info extenders add to info objects.
//! When a token is destroyed, all the extensions associated to it will be removed.
class token
{
	KM_NO_COPY_NO_MOVE(token)

public:
	KM_RTTI_API token() noexcept;
	KM_RTTI_API ~token();
};

//! \brief Global signal emitted when an extension token is destroyed.
//! \details Info objects that contain extensions should connect to this signal to remove the associated extensions.
//! \param t_token The extension token being removed.
KM_RTTI_API extern signal_sink<token const* /*t_token*/> signal_token_removed;

}
