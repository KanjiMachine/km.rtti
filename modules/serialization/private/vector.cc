//!
//! \file   vector.cc
//! \author KanjiMachine
//! \brief  Serialization of RTTI vectors.
//!

#include "vector.h"

// km.common
#include <km/format_string.h>

// km.rtti
#include <km/rtti/data.h>

// km.serialization
#include <km/serialization/archive.h>
#include <km/serialization/context.h>
#include <km/serialization/error.h>
#include <km/serialization/interfaces/variant.h>
#include <km/serialization/interfaces/container.h>
#include <km/serialization/traits.h>

#include "context.h"
#include "data.h"
#include "object.h"
#include "type.h"

namespace km::rtti::serialization::detail_vector
{

//! \brief Implementation of the 'variant' serialization interface for 'km::rtti::vector'.
class _variant_impl : public variant
{
public:
	explicit _variant_impl(vector& t_vector) :
		m_vector{ t_vector },
		m_set_const{}
	{
	}

	// variant
	virtual bool has_value() const noexcept override
	{
		return m_vector.is_valid();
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

			// Const-ness is applied after the values have been serialized (if the type is const).
			if (!m_vector.set_element_cvr_type(object_type.without_const()))
			{
				const_string_view const type_name = object_type.get_unqualified_type().get_name();
				throw runtime_error{
					t_archive,
					"Cannot restore RTTI vector; type '" KM_FMT_STRING_VIEW "' is not a valid RTTI vector type, or the information restored contains qualifiers other than 'const'.",
					KM_FMTARG_STRING_VIEW(type_name)
				};
			}
			m_set_const = object_type.is_const();
		}
		else
		{
			t_archive(m_vector.get_element_cvr_type());
		}
	}

	virtual void serialize_value(archive& t_archive) override
	{
		t_archive(size_and_content(m_vector));
		if (t_archive.is_input() && m_set_const)
		{
			m_vector.set_const();
		}
	}
	// ~variant

private:
	vector& m_vector;
	bool m_set_const;
};

class _container_impl : public container
{
public:
	explicit _container_impl(vector& t_vector, std::size_t t_size, archive& t_archive, bool t_include_size = true) :
		container{ container_feature::include_size * t_include_size },
		m_archive{ t_archive },
		m_vector{ t_vector },
		m_can_resize{ t_include_size && t_archive.is_input() },
		m_it{ m_vector.begin() },
		m_context{ t_archive },
		m_value_serialization_proxy{ query_data<proxy>(m_vector.get_element_type()) }
	{
		if (t_archive.is_input())
		{
			if (m_value_serialization_proxy == nullptr)
			{
				const_string_view const element_type_name = m_vector.get_element_type().get_name();
				throw runtime_error{
					t_archive,
					"Cannot serialize RTTI vector's values because its value type '" KM_FMT_STRING_VIEW "' is not serializable (serialization proxy not found).",
					KM_FMTARG_STRING_VIEW(element_type_name)
				};
			}

			// Don't call 'vector::resize()' unless strictly necessary.
			// If the size is different, then we're sure that the vector isn't const.
			if (m_vector.size() != t_size)
			{
				_resize(t_size);
			}
		}
	}

	// container
	virtual std::size_t get_size() const noexcept override
	{
		return m_vector.get_size();
	}

	virtual void resize(std::size_t t_new_size) override
	{
		if (m_can_resize)
		{
			_resize(t_new_size);
		}
		else
		{
			const_string_view const element_type_name = m_vector.get_element_type().get_name();
			throw runtime_error{
				m_archive,
				"This instance of RTTI vector (with element type '" KM_FMT_STRING_VIEW "') cannot be resized (requested size: %zu, current size: %zu).",
				KM_FMTARG_STRING_VIEW(element_type_name),
				t_new_size,
				m_vector.get_size()
			};
		}
	}

	virtual void serialize_next_element(archive& t_archive) override
	{
		if (m_it != m_vector.end())
		{
			object const element = *(m_it++);
			(*m_value_serialization_proxy)(t_archive, element);
		}
		else
		{
			const_string_view const element_type_name = m_vector.get_element_type().get_name();
			throw runtime_error{
				t_archive,
				"Attempting to serialize more elements than available (%zu) in the RTTI vector with element type '" KM_FMT_STRING_VIEW "'.",
				m_vector.get_size(),
				KM_FMTARG_STRING_VIEW(element_type_name)
			};
		}
	}
	// ~container

private:
	void _resize(std::size_t t_size)
	{
		if (!m_context)
		{
			if (!m_vector.resize(t_size, default_initialization))
			{
				const_string_view const element_type_name = m_vector.get_element_type().get_name();
				throw runtime_error{
					m_archive,
					"Cannot restore RTTI vector size; failed default initialization of new values of type '" KM_FMT_STRING_VIEW "'.",
					KM_FMTARG_STRING_VIEW(element_type_name)
				};
			}
		}
		else
		{
			if (!m_vector.resize(t_size, custom_initialization, m_context->arguments))
			{
				const_string_view const element_type_name = m_vector.get_element_type().get_name();
				throw runtime_error{
					m_archive,
					"Cannot restore RTTI vector size; failed custom initialization of new values of type '" KM_FMT_STRING_VIEW "'.",
					KM_FMTARG_STRING_VIEW(element_type_name)
				};
			}
		}
		m_it = m_vector.begin();
	}

private:
	archive& m_archive;
	vector& m_vector;
	bool m_can_resize;
	vector::iterator m_it;
	exclusive_context_access<custom_initialization_context const> m_context;
	proxy const* m_value_serialization_proxy;
};

}

KM_SERIALIZATION_INTERFACE_IMPLEMENTATION((km::rtti::serialization::detail_vector::_variant_impl), (km::serialization::variant))
KM_SERIALIZATION_INTERFACE_IMPLEMENTATION((km::rtti::serialization::detail_vector::_container_impl), (km::serialization::container))

namespace km::rtti
{

void serialize(serialization::archive& t_archive, vector& t_object)
{
	t_archive(serialization::detail_vector::_variant_impl{ t_object });
}

namespace serialization::detail_vector
{

void _size_and_content::serialize(archive& t_archive)
{
	if (m_allow_input || t_archive.is_output())
	{
		t_archive(_container_impl{ m_vector, m_vector.get_size(), t_archive, true });
	}
	else
	{
		throw logic_error{
			t_archive,
			"Cannot restore RTTI vector's size because the vector itself is const-qualified."
		};
	}
}

void _content_only::serialize(archive& t_archive)
{
	if (m_allow_input || t_archive.is_output())
	{
		t_archive(_container_impl{ m_vector, m_expected_size, t_archive, false });
	}
	else
	{
		throw logic_error{
			t_archive,
			"Cannot restore RTTI vector's size because the vector itself is const-qualified."
		};
	}
}

}

}
