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

#include "assert_helper.h"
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
}

function_info::~function_info()
{
	// Remove all the attached data and execute the cleanup handlers while this info is still valid.
	cleanup();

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
	return true;
}

bool function_info::set_name(std::string_view t_name)
{
	m_name = t_name;
	return true;
}

bool function_info::set_return_type(cvr_type t_return_type)
{
	m_return_type = t_return_type;
	return true;
}

bool function_info::add_formal_argument(span<std::unique_ptr<formal_argument_info>> t_formal_arguments, extenders::info_extender const* t_owner, std::size_t t_begin_index)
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
		[t_owner](std::unique_ptr<formal_argument_info> t_info) -> formal_argument_data
		{
			return { std::move(t_info), t_owner };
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
	return true;
}

void function_info::remove_extensions(extenders::info_extender const& t_owner)
{
	basic_info::remove_extensions(t_owner);

	auto const filter =
		[&t_owner](formal_argument_data const& t_data) -> bool
		{
			if (&t_owner == t_data.owner)
			{
				return true;
			}

			// The formal argument is not removed, but it might have extensions owned by t_owner.
			t_data.data->remove_extensions(t_owner);
			return false;
		};

	m_formal_arguments.erase(
		std::remove_if(
			m_formal_arguments.begin(),
			m_formal_arguments.end(),
			filter),
		m_formal_arguments.end());
}

}
