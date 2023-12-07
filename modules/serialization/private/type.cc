//!
//! @file   type.cc
//! @author KanjiMachine
//! @brief  Serialization of RTTI type identifiers.
//!

#include "type.h"

// C++
#include <cstdint>

// km.common
#include <km/bit_mask.h>

// km.serialization
#include <km/serialization/archive.h>
#include <km/serialization/error.h>
#include <km/serialization/types/enum.h>
#include <km/serialization/types/km_bit_mask.h>
#include <km/serialization/types/km_uuid.h>

// km.rtti
#include <km/rtti/data.h>

#include "data.h"
#include "id_map.h"

namespace km::rtti
{

void save(serialization::archive& t_archive, type const& t_object)
{
	uuid serialization_uuid;

	// Invalid type -> nil UUID.
	if (t_object.is_valid())
	{
		serialization::id const* serialization_id = query_data<serialization::id>(t_object);
		if (serialization_id)
		{
			serialization_uuid = *serialization_id;
		}

		if (serialization_uuid == uuid::nil())
		{
			const_string_view const type_name = t_object.get_name();
			throw serialization::runtime_error{
				t_archive,
				"RTTI type '" KM_FMT_STRING_VIEW "' is not serializable because it doesn't have a valid serialization ID.",
				KM_FMTARG_STRING_VIEW(type_name)
			};
		}
	}

	t_archive(serialization_uuid);
}

void restore(serialization::archive& t_archive, type& t_object)
{
	uuid serialization_uuid;
	t_archive(serialization_uuid);

	if (serialization_uuid != uuid::nil())
	{
		t_object = serialization::id_map::get_instance().find_type(serialization_uuid);
		if (!t_object.is_valid())
		{
			throw serialization::runtime_error{
				t_archive,
				"Could not resolve serialization ID '%s' into any known RTTI type.",
				serialization_uuid.to_string().c_str()
			};
		}
	}
	else // Nil UUID -> invalid type.
	{
		t_object = type::invalid();
	}
}

namespace serialization
{

//! @brief Serializable bit mask enum type that contains the cvr-qualifiers of 'km::rtti::cvr_type'.
enum class cvr_qualifier : std::uint8_t
{
	none = 0,
	is_const = bit_8(0),
	is_volatile = bit_8(1),
	is_lvalue_reference = bit_8(2),
	is_rvalue_reference = is_lvalue_reference | bit_8(3)
};
KM_DEFINE_BIT_MASK_TYPE(cvr_qualifiers, cvr_qualifier)

}

void save(serialization::archive& t_archive, cvr_type const& t_object)
{
	t_archive(t_object.get_unqualified_type(), "type");
	if (t_object.is_valid())
	{
		serialization::cvr_qualifiers const qualifiers =
			(serialization::cvr_qualifier::is_const * t_object.is_const()) |
			(serialization::cvr_qualifier::is_volatile * t_object.is_volatile()) |
			(serialization::cvr_qualifier::is_lvalue_reference * t_object.is_lvalue_reference()) |
			(serialization::cvr_qualifier::is_rvalue_reference * t_object.is_rvalue_reference());
		t_archive(qualifiers, "qualifiers");
	}
}

void restore(serialization::archive& t_archive, cvr_type& t_object)
{
	type unqualified_type;
	t_archive(unqualified_type, "type");
	if (unqualified_type.is_valid())
	{
		serialization::cvr_qualifiers qualifiers;
		t_archive(qualifiers, "qualifiers");
		t_object = cvr_type{
			unqualified_type,
			qualifiers.has(serialization::cvr_qualifier::is_const),
			qualifiers.has(serialization::cvr_qualifier::is_volatile),
			qualifiers.has(serialization::cvr_qualifier::is_lvalue_reference),
			qualifiers.has(serialization::cvr_qualifier::is_rvalue_reference)
		};
	}
	else
	{
		t_object = cvr_type::invalid();
	}
}

}

KM_SERIALIZATION_ENUMERATION_BEGIN(km::rtti::serialization::cvr_qualifier)
KM_SERIALIZATION_ENUMERATOR(km::rtti::serialization::cvr_qualifier::none, "none")
KM_SERIALIZATION_ENUMERATOR(km::rtti::serialization::cvr_qualifier::is_const, "const")
KM_SERIALIZATION_ENUMERATOR(km::rtti::serialization::cvr_qualifier::is_volatile, "volatile")
KM_SERIALIZATION_ENUMERATOR(km::rtti::serialization::cvr_qualifier::is_lvalue_reference, "reference")
KM_SERIALIZATION_ENUMERATOR(km::rtti::serialization::cvr_qualifier::is_rvalue_reference, "rvalue_reference")
KM_SERIALIZATION_ENUMERATION_END()
