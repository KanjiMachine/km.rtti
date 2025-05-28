//!
//! \file   info/formal_argument_info.cc
//! \author KanjiMachine
//! \brief  Description of a function's formal argument.
//!

#include "info/formal_argument_info.h"

#include "extensions/token.h"
#include "formal_argument.h"
#include "object.h"

namespace km::rtti::info
{

namespace _formal_argument_info
{

//! \brief Formal argument removed signal.
//! \param t_formal_argument Identifier of the formal argument being removed.
static signal<formal_argument /*t_formal_argument*/> signal_removed;

static bool is_default_value_compatible(object const& t_default_value, cvr_type t_formal_argument_type)
{
	return t_default_value.can_cast(t_formal_argument_type);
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
	_formal_argument_info::signal_removed(this);
}

bool formal_argument_info::set_type(cvr_type t_type)
{
	if ((m_type != t_type) && (!t_type.is_valid() || t_type.get_unqualified_type().is_object()))
	{
		m_type = t_type;
		// Invalidate default value if incompatible with the new type.
		if (!_formal_argument_info::is_default_value_compatible(*m_default_value.data.get(), m_type))
		{
			m_default_value.data->destroy();
		}
		_update_function_traits();
	}

	return true;
}

bool formal_argument_info::set_name(const_string_view t_name) noexcept
{
	m_name = t_name;
	return true;
}

bool formal_argument_info::set_default_value(object&& t_default_value, extensions::token const* t_token)
{
	if (!t_default_value.is_empty() && !_formal_argument_info::is_default_value_compatible(t_default_value, m_type))
	{
		// The new default value is not compatible with the formal argument's type.
		return false;
	}

	*m_default_value.data = std::move(t_default_value);
	m_default_value.owner = t_token;
	return true;
}

void formal_argument_info::clear_default_value() noexcept
{
	m_default_value.data->destroy();
	m_default_value.owner = nullptr;
}

void formal_argument_info::_update_function_traits() noexcept
{
	if (m_function.is_valid())
	{
		m_function.m_info->_update_automatic_traits();
	}
}

void formal_argument_info::on_type_removed(type t_type) noexcept
{
	if (t_type == m_default_value.data->get_type())
	{
		clear_default_value();
	}
}

void formal_argument_info::on_token_removed(extensions::token const* t_token) noexcept
{
	if (t_token == m_default_value.owner)
	{
		clear_default_value();
	}
}

}

namespace km::rtti
{

KM_RTTI_API signal_sink<formal_argument> signal_formal_argument_removed =
	info::_formal_argument_info::signal_removed.sink();

}
