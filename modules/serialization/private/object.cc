//!
//! \file   object.cc
//! \author KanjiMachine
//! \brief  Serialization of RTTI objects.
//!

#include "object.h"

// km.common
#include <km/format_string.h>

// km.rtti
#include <km/rtti/data.h>

// km.serialization
#include <km/serialization/archive.h>
#include <km/serialization/context.h>
#include <km/serialization/error.h>
#include <km/serialization/interfaces/variant.h>
#include <km/serialization/traits.h>

#include "context.h"
#include "data.h"
#include "type.h"

namespace km::rtti::serialization::detail_object
{

//! \brief Implementation of the 'variant' serialization interface for 'km::rtti::object'.
class _variant_impl : public variant
{
public:
	explicit _variant_impl(object& t_object, archive& t_archive) :
		m_object{ t_object },
		m_set_const{},
		m_context{ t_archive }
	{
	}

	// variant
	virtual bool has_value() const noexcept override
	{
		return !m_object.is_empty();
	}

	virtual void serialize_type(archive& t_archive) override
	{
		if (t_archive.is_input())
		{
			cvr_type object_type;
			t_archive(object_type);
			if (object_type.is_reference() || object_type.is_volatile())
			{
				throw runtime_error{
					t_archive,
					"Cannot restore RTTI object; the restored type is a reference or it's volatile-qualified."
				};
			}

			m_object.destroy();
			if (object_type.is_valid())
			{
				type const unqualified_object_type = object_type.get_unqualified_type();
				if (!m_context)
				{
					if (!m_object.create(default_initialization, unqualified_object_type))
					{
						const_string_view const type_name = unqualified_object_type.get_name();
						throw runtime_error{
							t_archive,
							"Cannot restore RTTI object; failed default initialization of a value of type '" KM_FMT_STRING_VIEW "'.",
							KM_FMTARG_STRING_VIEW(type_name)
						};
					}
				}
				else
				{
					if (!m_object.create(custom_initialization, unqualified_object_type, m_context->arguments))
					{
						const_string_view const type_name = unqualified_object_type.get_name();
						throw runtime_error{
							t_archive,
							"Cannot restore RTTI object; failed custom initialization of a value of type '" KM_FMT_STRING_VIEW "'.",
							KM_FMTARG_STRING_VIEW(type_name)
						};
					}
				}

				// If the serialized type is const, then we must apply const-ness after serializing the value.
				m_set_const = object_type.is_const();
			}
			else
			{
				m_set_const = false;
			}
		}
		else
		{
			cvr_type const object_type = m_object.get_cvr_type();
			if (!object_type.is_reference() && !object_type.is_volatile())
			{
				t_archive(object_type);
			}
			else
			{
				throw runtime_error{
					t_archive,
					"Cannot save RTTI object; the object contains either a reference or its content is volatile-qualified."
				};
			}
		}
	}

	virtual void serialize_value(archive& t_archive) override
	{
		t_archive(content_only(m_object));
		if (t_archive.is_input() && m_set_const)
		{
			m_object.set_const();
		}
	}
	// ~variant

private:
	object& m_object;
	bool m_set_const;
	exclusive_context_access<custom_initialization_context const> m_context;
};

}

KM_SERIALIZATION_INTERFACE_IMPLEMENTATION((km::rtti::serialization::detail_object::_variant_impl), (km::serialization::variant))

namespace km::rtti
{

void serialize(serialization::archive& t_archive, object& t_object)
{
	t_archive(serialization::detail_object::_variant_impl{ t_object, t_archive });
}

namespace serialization::detail_object
{

void _content_only::serialize(archive& t_archive)
{
	proxy const* const serialization_proxy = query_data<proxy>(m_object.get_type());
	if (serialization_proxy)
	{
		(*serialization_proxy)(t_archive, m_object);
	}
	else
	{
		const_string_view const type_name = m_object.get_type().get_name();
		throw runtime_error{
			t_archive,
			"Cannot serialize RTTI object because its value type '" KM_FMT_STRING_VIEW "' is not serializable (serialization proxy not found).",
			KM_FMTARG_STRING_VIEW(type_name)
		};
	}
}

}

}
