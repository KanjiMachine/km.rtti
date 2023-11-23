//!
//! @file   info/formal_argument_info.cc
//! @author KanjiMachine
//! @brief  Description of a function's formal argument.
//!

#include "info/formal_argument_info.h"

#include "extensions/token.h"
#include "formal_argument.h"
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

formal_argument_info::formal_argument_info(function t_function) :
	basic_info{},
	m_function{ t_function },
	m_type{},
	m_name{},
	m_default_value{ std::make_unique<object>() }
{
	signal_type_removed.connect(*this, &formal_argument_info::on_type_removed);
	extensions::signal_token_removed.connect(*this, &formal_argument_info::on_token_removed);
}

formal_argument_info::~formal_argument_info()
{
	signal_formal_argument_removed(this);
}

bool formal_argument_info::set_type(cvr_type t_type)
{
	if (m_type != t_type)
	{
		m_type = t_type;
		// Invalidate default value if incompatible with the new type.
		if (!detail_formal_argument_info::is_default_value_compatible(*m_default_value.data.get(), m_type))
		{
			m_default_value.data->destroy();
		}
		_update_function_traits();
	}

	return true;
}

bool formal_argument_info::set_name(const_string_view t_name)
{
	m_name = t_name;
	return true;
}

bool formal_argument_info::set_default_value(object&& t_default_value, extensions::token const* t_token)
{
	if (!t_default_value.is_empty() && !detail_formal_argument_info::is_default_value_compatible(t_default_value, m_type))
	{
		// The new default value is not compatible with the formal argument's type.
		return false;
	}

	*m_default_value.data = std::move(t_default_value);
	m_default_value.owner = t_token;
	return true;
}

void formal_argument_info::clear_default_value()
{
	m_default_value.data->destroy();
	m_default_value.owner = nullptr;
}

void formal_argument_info::_update_function_traits()
{
	if (m_function.is_valid())
	{
		m_function.m_info->_update_traits();
	}
}

void formal_argument_info::on_type_removed(type t_type)
{
	if (t_type == m_default_value.data->get_type())
	{
		clear_default_value();
	}
}

void formal_argument_info::on_token_removed(extensions::token const* t_token)
{
	if (t_token == m_default_value.owner)
	{
		clear_default_value();
	}
}

}
