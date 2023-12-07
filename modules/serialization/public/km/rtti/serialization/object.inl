//!
//! @file   km/rtti/serialization/object.inl
//! @author KanjiMachine
//! @brief  Serialization of RTTI objects.
//!

#pragma once

#include "object.h"

// km.serialization
#include <km/serialization/traits.h>

namespace km::rtti::serialization
{

namespace detail_object
{

//! @brief Decorator class that serializes only the value of an RTTI object.
class _value_only
{
public:
	explicit _value_only(object const& t_object) noexcept :
		m_object{ t_object }
	{
	}

	KM_RTTI_SERIALIZATION_API void serialize(archive& t_archive);

private:
	object const& m_object;
};

}

inline auto value_only(object const& t_object) noexcept
{
	return detail_object::_value_only{ t_object };
}

}

KM_SERIALIZATION_TRANSPARENT_DECORATOR((km::rtti::serialization::detail_object::_value_only))
