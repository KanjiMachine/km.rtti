//!
//! @file   details/function_traits.inl
//! @author KanjiMachine
//! @brief  Function traits helpers.
//!

#pragma once

#include "function_traits.h"

#include "assert_helper.h"
#include "type.h"
#include "info/formal_argument_info.h"
#include "info/function_info.h"

namespace km::rtti::function_helpers
{

bool is_global(info::function_info const& t_info)
{
	return !t_info.get_object_type().is_valid();
}

bool is_member(info::function_info const& t_info)
{
	return t_info.get_object_type().is_valid();
}

bool is_static_member(info::function_info const& t_info)
{
	return is_member(t_info)
		&& (t_info.get_traits() & info::function_trait::is_static);
}

bool is_non_static_member(info::function_info const& t_info)
{
	return is_member(t_info)
		&& !(t_info.get_traits() & info::function_trait::is_static);
}

bool is_const_member(info::function_info const& t_info)
{
	return is_non_static_member(t_info)
		&& (t_info.get_traits() & info::function_trait::is_const);
}

bool is_volatile_member(info::function_info const& t_info)
{
	return is_non_static_member(t_info)
		&& (t_info.get_traits() & info::function_trait::is_volatile);
}

bool is_constructor(info::function_info const& t_info)
{
	return is_static_member(t_info)
		&& (t_info.get_return_type() == cvr_type{ t_info.get_object_type() });
}

bool may_be_converting_constructor(info::function_info const& t_info)
{
	if (!is_constructor(t_info) || (t_info.get_formal_arguments().size() != 1))
	{
		return false;
	}

	info::formal_argument_info const* const argument_info = t_info.get_formal_arguments()[0].data.get();
	KM_RTTI_ASSERT(argument_info);

	// The argument must be passed either by value or const lvalue reference.
	cvr_type const argument_type = argument_info->get_type();
	return argument_type.is_valid()
		&& argument_type.get_unqualified_type() != t_info.get_object_type()
		&& ((argument_type == cvr_type{ argument_type.get_unqualified_type() }) || (argument_type == cvr_type{ argument_type.get_unqualified_type(), true, false, true, false }));
}

bool is_converting_constructor(info::function_info const& t_info)
{
	// Checking the traits first is faster if it's not a converter.
	return (t_info.get_traits() & info::function_trait::is_converter)
		&& may_be_converting_constructor(t_info);
}

bool may_be_conversion_operator(info::function_info const& t_info)
{
	return is_non_static_member(t_info)
		&& t_info.get_formal_arguments().empty()
		&& (t_info.get_return_type().get_unqualified_type() != t_info.get_object_type())
		&& (t_info.get_return_type() == cvr_type{ t_info.get_return_type().get_unqualified_type() });
}

bool is_conversion_operator(info::function_info const& t_info)
{
	// Checking the traits first is faster if it's not a converter.
	return (t_info.get_traits() & info::function_trait::is_converter)
		&& may_be_conversion_operator(t_info);
}

}
