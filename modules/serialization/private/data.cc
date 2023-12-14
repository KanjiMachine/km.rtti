//!
//! @file   data.cc
//! @author KanjiMachine
//! @brief  Data definitions used by RTTI serialization.
//!

#include "data.h"

// C++
#include <utility>

// km.rtti
#include <km/rtti/object.h>

// km.serialization
#include <km/serialization/error.h>

#include "id_map.h"

namespace km::rtti::serialization
{

id::id(km::uuid const& t_uuid) noexcept :
	m_uuid{ t_uuid }
{
	if (!m_uuid.is_random())
	{
		m_uuid = uuid::nil();
	}
	_invalidate_id_map();
}

id::id(id&& t_other) noexcept :
	m_uuid{ std::move(t_other.m_uuid) }
{
}

id::~id()
{
	_invalidate_id_map();
}

id& id::operator=(id&& t_other) noexcept
{
	if (this != &t_other)
	{
		_invalidate_id_map();
		m_uuid == std::move(t_other.m_uuid);
	}
	return *this;
}

//! @brief Invalidate the ID map, but only if this serialization ID is valid.
void id::_invalidate_id_map() noexcept
{
	if (m_uuid != uuid::nil())
	{
		id_map::get_instance().invalidate();
	}
}

proxy::proxy(function_type t_function) noexcept :
	m_function{ t_function }
{
}

proxy::proxy(proxy&& t_other) noexcept :
	m_function{ std::exchange(t_other.m_function, nullptr) }
{
}

proxy& proxy::operator=(proxy&& t_other) noexcept
{
	if (this != &t_other)
	{
		m_function = std::exchange(t_other.m_function, nullptr);
	}
	return *this;
}

void proxy::operator()(archive& t_archive, object const& t_object) const
{
	if (m_function)
	{
		void* value = nullptr;
		if (t_archive.is_input())
		{
			value = t_object.get_raw_pointer();
		}
		else
		{
			value = const_cast<void*>(t_object.get_raw_const_pointer());
		}
		if (value)
		{
			m_function(t_archive, value, t_object.get_type());
			return;
		}

		throw runtime_error{
			t_archive,
			"Failed to serialize value of RTTI object; the object is either empty or has incompatible cv-qualifiers'.",
		};
	}

	throw logic_error{
		t_archive,
		"Failed to serialize value of RTTI object; this proxy is invalid."
	};
}

use_enum_rtti_data::use_enum_rtti_data(type_id t_type_id, type t_type) noexcept :
	m_type_id{ t_type_id },
	m_type{ t_type }
{
	if (!register_enumerator_provider(t_type_id, enumerator_provider_priority, this))
	{
		m_type_id = type_id::invalid();
		m_type = type::invalid();
	}
}

use_enum_rtti_data::~use_enum_rtti_data()
{
	if (m_type_id.is_valid())
	{
		unregister_enumerator_provider(m_type_id, this);
	}
}

std::size_t use_enum_rtti_data::get_enumerators_count() const noexcept
{
	return m_type.get_enumerators_count();
}

const_string_view use_enum_rtti_data::get_enumerator_name(std::size_t t_index) const
{
	return m_type.get_enumerator_name(t_index);
}

void use_enum_rtti_data::get_enumerator_value(std::size_t t_index, void* t_out_value) const
{
	object const enumerator_value = m_type.get_enumerator_value(t_index);
	void const* const enumerator_value_pointer = enumerator_value.get_raw_const_pointer();
	if (enumerator_value_pointer)
	{
		m_type.assign(t_out_value, copy_initialization, enumerator_value_pointer);
	}
}

void rebuild_id_map()
{
	id_map::get_instance().rebuild();
}

}
