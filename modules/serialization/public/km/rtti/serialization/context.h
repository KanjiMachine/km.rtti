//!
//! \file   km/rtti/serialization/context.h
//! \author KanjiMachine
//! \brief  Serialization contexts used by RTTI serialization.
//!

#pragma once

// km.common
#include <km/span.h>

namespace km::rtti
{
class object;
}

namespace km::serialization {}

namespace km::rtti::serialization
{

using namespace km::serialization;

//! \brief Serialization context that allows to use custom initialization instead of default initialization when serializing RTTI objects.
struct custom_initialization_context
{
	//! \brief The arguments to forward to the value type's custom constructor.
	span<object const> arguments;
};

}
