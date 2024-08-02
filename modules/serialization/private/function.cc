//!
//! \file   function.cc
//! \author KanjiMachine
//! \brief  Serialization of RTTI function identifiers.
//!

#include "function.h"

// km.serialization
#include <km/serialization/archive.h>
#include <km/serialization/error.h>
#include <km/serialization/types/km_uuid.h>

// km.rtti
#include <km/rtti/data.h>

#include "data.h"
#include "id_map.h"

namespace km::rtti
{

void save(serialization::archive& t_archive, function const& t_object)
{
	uuid serialization_uuid;

	// Invalid function -> nil UUID.
	if (t_object.is_valid())
	{
		serialization::id const* serialization_id = query_data<serialization::id>(t_object);
		if (serialization_id)
		{
			serialization_uuid = *serialization_id;
		}

		if (serialization_uuid == uuid::nil())
		{
			const_string_view const function_name = t_object.get_name();
			throw serialization::runtime_error{
				t_archive,
				"RTTI function '" KM_FMT_STRING_VIEW "' is not serializable because it doesn't have a valid serialization ID.",
				KM_FMTARG_STRING_VIEW(function_name)
			};
		}
	}

	t_archive(serialization_uuid);
}

void restore(serialization::archive& t_archive, function& t_object)
{
	uuid serialization_uuid;
	t_archive(serialization_uuid);

	if (serialization_uuid != uuid::nil())
	{
		t_object = serialization::id_map::get_instance().find_function(serialization_uuid);
		if (!t_object.is_valid())
		{
			throw serialization::runtime_error{
				t_archive,
				"Could not resolve serialization ID '%s' into any known RTTI function.",
				serialization_uuid.to_string().c_str()
			};
		}
	}
	else // Nil UUID -> invalid function.
	{
		t_object = function::invalid();
	}
}

}
