//!
//! \file   info/function_info.cc
//! \author KanjiMachine
//! \brief  Description of a function.
//!

#include "info/function_info.h"

// C++
#include <utility>

// km.common
#include <km/math_utils.h>

#include "assert.h"
#include "extensions/token.h"
#include "function.h"
#include "registry.h"
#include "system_private.h"
#include "info/formal_argument_info.h"

namespace km::rtti::info
{

namespace _function_info
{

//! \brief Function removed signal.
//! \param t_function Identifier of the function being removed.
static signal<function /*t_function*/> signal_removed;

}

function_info::function_info() :
	function_info{ type::invalid() }
{
}

function_info::function_info(type t_object_type) :
	basic_info{},
	m_object_type{ t_object_type },
	m_traits{ function_trait::none },
	m_name{},
	m_return_type{},
	m_formal_arguments{},
	m_invoke_proxy{}
{
	KM_RTTI_ASSERT(!t_object_type.is_valid() || t_object_type.is_object(), "km::rtti::info::function_info: The object type must be either invalid or an object type.");

	if (!m_object_type.is_valid())
	{
		// This is a global function. Add it to the global registry.
		KM_RTTI_ASSERT(
			detail_rtti::global_registry_instance != nullptr,
			"Function info object cannot be constructed if the RTTI system is not available."
		);
		detail_rtti::global_registry_instance->add_function(this);
	}

	extensions::signal_token_removed.connect(*this, &function_info::on_token_removed);
	_update_automatic_traits();
}

function_info::~function_info()
{
	_function_info::signal_removed(this);

	if (!m_object_type.is_valid())
	{
		// This is a global function. Remove it from the global registry.
		KM_RTTI_ASSERT_NOEXCEPT(
			detail_rtti::global_registry_instance != nullptr,
			"Function info object cannot be destroyed if the RTTI system is not available."
		);
		detail_rtti::global_registry_instance->remove_function(this);
	}
}

bool function_info::set_traits(function_traits t_traits) noexcept
{
	m_traits = t_traits;
	if (!m_object_type.is_valid())
	{
		m_traits.remove(function_trait::is_static | function_trait::is_const | function_trait::is_volatile | function_trait::should_be_converter);
	}
	_update_automatic_traits();
	return true;
}

bool function_info::set_name(const_string_view t_name) noexcept
{
	m_name = t_name;
	return true;
}

bool function_info::set_return_type(cvr_type t_return_type) noexcept
{
	if (!t_return_type.is_valid() || t_return_type.get_unqualified_type().is_void() || t_return_type.get_unqualified_type().is_object())
	{
		m_return_type = t_return_type;
		_update_automatic_traits();
		return true;
	}
	return false;
}

bool function_info::add_formal_arguments(span<std::unique_ptr<formal_argument_info>> t_formal_arguments, extensions::token const* t_token, std::size_t t_begin_index)
{
	// Check that all the formal arguments to add are valid.
	for (std::unique_ptr<formal_argument_info> const& argument_info : t_formal_arguments)
	{
		if ((argument_info == nullptr) || (argument_info->get_function() != this))
		{
			return false;
		}
	}

	auto const insert =
		[t_token](std::unique_ptr<formal_argument_info> t_info) -> formal_argument_data
		{
			return { std::move(t_info), t_token };
		};

	m_formal_arguments.reserve(m_formal_arguments.size() + t_formal_arguments.get_size());
	if (t_begin_index >= m_formal_arguments.size())
	{
		// Append.
		std::transform(
			std::make_move_iterator(t_formal_arguments.begin()),
			std::make_move_iterator(t_formal_arguments.end()),
			std::back_inserter(m_formal_arguments),
			insert);
	}
	else
	{
		// Insert at t_begin_index.
		std::transform(
			std::make_move_iterator(t_formal_arguments.begin()),
			std::make_move_iterator(t_formal_arguments.end()),
			std::inserter(m_formal_arguments, m_formal_arguments.begin() + t_begin_index),
			insert);
	}
	_update_automatic_traits();
	return true;
}

bool function_info::remove_formal_arguments(std::size_t t_begin_index, std::size_t t_count)
{
	std::size_t const begin_index = std::min(t_begin_index, m_formal_arguments.size());
	std::size_t const end_index = std::min(sum_no_overflow(begin_index, t_count), m_formal_arguments.size());
	if (begin_index == end_index)
	{
		// Nothing to erase.
		return false;
	}

	m_formal_arguments.erase(m_formal_arguments.cbegin() + begin_index, m_formal_arguments.cbegin() + end_index);
	_update_automatic_traits();
	return true;
}

bool function_info::set_invoke_proxy(operations::function_invoke t_invoke_proxy) noexcept
{
	m_invoke_proxy = t_invoke_proxy;
	_update_automatic_traits();
	return true;
}

namespace detail_function_info
{

//! \brief Check if a type represents an argument/return value passed/returned by value or not.
//! \param t_argument_type The formal argument's type.
//! \return true if it's passed by value; false otherwise.
static bool is_by_value(cvr_type t_argument_type) noexcept
{
	return t_argument_type == t_argument_type.get_unqualified_type();
}

//! \brief Check if a type represents an argument/return value passed/returned by const lvalue reference or not.
//! \param t_argument_type The formal argument's type.
//! \return true if it's passed by const lvalue reference; false otherwise.
static bool is_by_const_lvalue_reference(cvr_type t_argument_type) noexcept
{
	return t_argument_type == cvr_type::const_lvalue_reference(t_argument_type.get_unqualified_type());
}

}

void function_info::_update_automatic_traits() noexcept
{
	m_traits.remove(function_trait::is_invocable | function_trait::is_member | function_trait::is_constructor | function_trait::can_be_converter);

	// Invocability requires valid return type and argument types, as well as a valid invoke proxy.
	if (m_invoke_proxy && m_return_type.is_valid())
	{
		bool arguments_are_valid = true;
		for (auto const& [formal_argument, owner] : m_formal_arguments)
		{
			if (!formal_argument->get_type().is_valid())
			{
				arguments_are_valid = false;
				break;
			}
		}
		if (arguments_are_valid)
		{
			m_traits.add(function_trait::is_invocable);
		}
	}

	if (m_object_type.is_valid())
	{
		m_traits.add(function_trait::is_member);
		if (m_traits.has(function_trait::is_static) && (m_return_type == m_object_type))
		{
			m_traits.add(function_trait::is_constructor);
		}
	}

	if (m_traits.has_all(function_trait::is_member | function_trait::is_static | function_trait::is_constructor))
	{
		// The function might be a converting constructor.
		if (m_formal_arguments.size() == 1)
		{
			cvr_type const argument_type = m_formal_arguments[0].data->get_type();
			if (argument_type.is_valid() && (argument_type.get_unqualified_type() != m_object_type) && (detail_function_info::is_by_value(argument_type) || detail_function_info::is_by_const_lvalue_reference(argument_type)))
			{
				m_traits.add(function_trait::can_be_converter);
			}
		}
	}
	else if ((m_traits & (function_trait::is_member | function_trait::is_static | function_trait::is_constructor | function_trait::is_const | function_trait::is_volatile)) == (function_trait::is_member | function_trait::is_const))
	{
		// The function might be a conversion operator.
		if (m_formal_arguments.empty() && m_return_type.is_valid() && (m_return_type.get_unqualified_type() != m_object_type) && (detail_function_info::is_by_value(m_return_type) || detail_function_info::is_by_const_lvalue_reference(m_return_type)))
		{
			m_traits.add(function_trait::can_be_converter);
		}
	}
}

void function_info::on_token_removed(extensions::token const* t_token)
{
	auto const filter = [t_token](auto const& t_data) { return t_token == t_data.owner; };

	auto const it = std::remove_if(m_formal_arguments.begin(), m_formal_arguments.end(), filter);
	m_formal_arguments.erase(it, m_formal_arguments.end());
	_update_automatic_traits();
}

}

namespace km::rtti
{

KM_RTTI_API signal_sink<function> signal_function_removed =
	info::_function_info::signal_removed.sink();

}
