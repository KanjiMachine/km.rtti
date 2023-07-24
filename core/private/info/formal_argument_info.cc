//!
//! @file   info/formal_argument_info.cc
//! @author KanjiMachine
//! @brief  Description of a function's formal argument.
//!

#include "info/formal_argument_info.h"

#include "object.h"

namespace km::rtti::info
{

namespace detail_formal_argument_info
{

static bool is_default_value_compatible(object const& t_default_value, cvr_type t_formal_argument_type)
{
	type const formal_argument_type = t_formal_argument_type.get_unqualified_type();
	if (!formal_argument_type.is_valid() || formal_argument_type.is_void())
	{
		// Arguments cannot be of void or invalid type, so the default value is invalid for sure.
		return false;
	}

	if (t_formal_argument_type.is_reference())
	{
		// Parameters passed by reference will be casted according to their cv-qualifiers.
		if (t_formal_argument_type.is_volatile())
		{
			if (t_formal_argument_type.is_const())
			{
				return (t_default_value.cast_const_volatile(formal_argument_type) != nullptr);
			}
			else
			{
				return (t_default_value.cast_volatile(formal_argument_type) != nullptr);
			}
		}
		else
		{
			if (t_formal_argument_type.is_const())
			{
				return (t_default_value.cast_const(formal_argument_type) != nullptr);
			}
			else
			{
				return (t_default_value.cast(formal_argument_type) != nullptr);
			}
		}
	}
	else
	{
		// Parameters passed by value will be copied, so cv-cast is enough.
		return (t_default_value.cast_const_volatile(formal_argument_type) != nullptr);
	}
}

}

formal_argument_info::formal_argument_info() :
	basic_info{},
	m_type{},
	m_name{},
	m_default_value{}
{
}

formal_argument_info::~formal_argument_info()
{
	// Remove all the attached data and execute the cleanup handlers while this info is still valid.
	cleanup();
}

bool formal_argument_info::set_type(cvr_type t_type)
{
	if (m_type != t_type)
	{
		m_type = t_type;
		// Invalidate default value if incompatible with the new type.
		if (!detail_formal_argument_info::is_default_value_compatible(m_default_value.data.get(), m_type))
		{
			m_default_value.data.invalidate();
		}
	}

	return true;
}

bool formal_argument_info::set_name(std::string_view t_name)
{
	m_name = t_name;
	return true;
}

bool formal_argument_info::set_default_value(object&& t_default_value, extenders::info_extender const* t_owner)
{
	if (!t_default_value.is_empty() && !detail_formal_argument_info::is_default_value_compatible(t_default_value, m_type))
	{
		// The new default value is not compatible with the formal argument's type.
		return false;
	}

	if (!m_default_value.data.set(std::move(t_default_value)))
	{
		// Data is unchanged.
		return false;
	}

	m_default_value.owner = t_owner;
	return true;
}

void formal_argument_info::remove_extensions(extenders::info_extender const& t_owner)
{
	basic_info::remove_extensions(t_owner);

	if (m_default_value.owner == &t_owner)
	{
		m_default_value.data.invalidate();
		m_default_value.owner = nullptr;
	}
}

formal_argument_info::default_value::default_value() :
	m_object{ std::make_unique<object>() }
{
}

formal_argument_info::default_value::~default_value()
{
	invalidate();
}

bool formal_argument_info::default_value::set(object&& t_object)
{
	invalidate();
	*m_object = std::move(t_object);
	type const value_type = m_object->get_type();
	if (value_type.is_valid())
	{
		// Register a cleanup handler with the default value's type.
		value_type.m_info->add_cleanup_handler(*this);
	}

	return true;
}

void formal_argument_info::default_value::invalidate()
{
	type const value_type = m_object->get_type();
	if (value_type.is_valid())
	{
		// Remove the cleanup handler from the default value's type.
		value_type.m_info->remove_cleanup_handler(*this);
	}

	m_object->destroy();
}

void formal_argument_info::default_value::info_cleanup_callback(basic_info& /*t_info*/)
{
	m_object->destroy();
}

}
