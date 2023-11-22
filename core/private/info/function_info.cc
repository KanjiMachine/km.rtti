//!
//! @file   info/function_info.cc
//! @author KanjiMachine
//! @brief  Description of a function.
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
	if (!m_object_type.is_valid())
	{
		// This is a global function. Add it to the global registry.
		KM_RTTI_ASSERT(detail_rtti::global_registry != nullptr, "function info object cannot be constructed if the RTTI system is not available.");
		detail_rtti::global_registry->add_function({ this });
	}

	extensions::signal_token_removed.connect(*this, &function_info::on_token_removed);
	_update_traits();
}

function_info::~function_info()
{
	signal_function_removed(this);

	if (!m_object_type.is_valid())
	{
		// This is a global function. Remove it from the global registry.
		KM_RTTI_ASSERT(detail_rtti::global_registry != nullptr, "function info object cannot be destroyed if the RTTI system is not available.");
		detail_rtti::global_registry->remove_function({ this });
	}
}

bool function_info::set_traits(function_traits t_traits)
{
	m_traits = t_traits;
	if (!m_object_type.is_valid())
	{
		m_traits.remove(function_trait::is_static | function_trait::is_const | function_trait::is_volatile | function_trait::is_converter);
	}
	_update_traits();
	return true;
}

bool function_info::set_name(const_string_view t_name)
{
	m_name = t_name;
	return true;
}

bool function_info::set_return_type(cvr_type t_return_type)
{
	m_return_type = t_return_type;
	_update_traits();
	return true;
}

bool function_info::add_formal_argument(span<std::unique_ptr<formal_argument_info>> t_formal_arguments, extensions::token const* t_token, std::size_t t_begin_index)
{
	// Check that all the formal arguments to add are valid.
	for (std::unique_ptr<formal_argument_info> const& argument_info : t_formal_arguments)
	{
		if (argument_info == nullptr)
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
	return true;
}

bool function_info::set_invoke_proxy(operations::function_invoke t_invoke_proxy)
{
	m_invoke_proxy = t_invoke_proxy;
	_update_traits();
	return true;
}

void function_info::_update_traits()
{
	m_traits.remove(function_trait::is_invocable | function_trait::is_member | function_trait::is_constructor);
	if (m_invoke_proxy)
	{
		m_traits.add(function_trait::is_invocable);
	}
	if (m_object_type.is_valid())
	{
		m_traits.add(function_trait::is_member);
		if (m_traits.has(function_trait::is_static) && (m_return_type == m_object_type))
		{
			m_traits.add(function_trait::is_constructor);
		}
	}
}

void function_info::on_token_removed(extensions::token const* t_token)
{
	auto const filter = [t_token](auto const& t_data) { return t_token == t_data.owner; };

	auto const it = std::remove_if(m_formal_arguments.begin(), m_formal_arguments.end(), filter);
	m_formal_arguments.erase(it, m_formal_arguments.end());
}

}
