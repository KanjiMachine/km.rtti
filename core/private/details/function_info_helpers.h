//!
//! @file   details/function_info_helpers.h
//! @author KanjiMachine
//! @brief  Function info traits helpers.
//!

#pragma once

#include "info/function_info.h"

namespace km::rtti::function_info_helpers
{

//! @brief Determine whether a function is invocable or not.
//! @param t_info The function info to check.
//! @return true if it's invocable; false otherwise.
static bool is_invocable(info::function_info const& t_info) noexcept
{
	return t_info.get_traits().has(info::function_trait::is_invocable);
}

//! @brief Determine whether a function is a global function or not.
//! @param t_info The function info to check.
//! @return true if it's a global function; false otherwise.
static bool is_global(info::function_info const& t_info) noexcept
{
	return !t_info.get_traits().has(info::function_trait::is_member);
}

//! @brief Determine whether a function is a member function or not.
//! @param t_info The function info to check.
//! @return true if it's a member function; false otherwise.
static bool is_member(info::function_info const& t_info) noexcept
{
	return t_info.get_traits().has(info::function_trait::is_member);
}

//! @brief Determine whether a function is a static member function or not.
//! @param t_info The function info to check.
//! @return true if it's a static member function; false otherwise.
static bool is_static_member(info::function_info const& t_info) noexcept
{
	return t_info.get_traits().has_all(info::function_trait::is_member | info::function_trait::is_static);
}

//! @brief Determine whether a function is a non-static member function or not.
//! @param t_info The function info to check.
//! @return true if it's a non-static member function; false otherwise.
static bool is_non_static_member(info::function_info const& t_info) noexcept
{
	return (t_info.get_traits() & (info::function_trait::is_member | info::function_trait::is_static)) == info::function_trait::is_member;
}

//! @brief Determine whether a function is a const member function or not.
//! @param t_info The function info to check.
//! @return true if it's a const member function; false otherwise.
static bool is_const(info::function_info const& t_info) noexcept
{
	return t_info.get_traits().has_all(info::function_trait::is_member | info::function_trait::is_const);
}

//! @brief Determine whether a function is a volatile member function or not.
//! @param t_info The function info to check.
//! @return true if it's a volatile member function; false otherwise.
static bool is_volatile(info::function_info const& t_info) noexcept
{
	return t_info.get_traits().has_all(info::function_trait::is_member | info::function_trait::is_volatile);
}

//! @brief Determine whether a function is a noexcept function or not.
//! @param t_info The function info to check.
//! @return true if it's a noexcept function; false otherwise.
static bool is_noexcept(info::function_info const& t_info) noexcept
{
	return t_info.get_traits().has(info::function_trait::is_noexcept);
}

//! @brief Determine whether a function is a constructor or not.
//! @param t_info The function info to check.
//! @return true if it's a constructor; false otherwise.
static bool is_constructor(info::function_info const& t_info) noexcept
{
	return t_info.get_traits().has_all(info::function_trait::is_member | info::function_trait::is_constructor);
}

//! @brief Determine whether a function is a conversion function or not.
//! @param t_info The function info to check.
//! @return true if it's a conversion function; false otherwise.
static bool is_converter(info::function_info const& t_info) noexcept
{
	return t_info.get_traits().has_all(info::function_trait::is_member | info::function_trait::can_be_converter | info::function_trait::should_be_converter);
}

//! @brief Determine whether a function is a converting constructor or not.
//! @param t_info The function info to check.
//! @return true if it's a converting constructor; false otherwise.
static bool is_converting_constructor(info::function_info const& t_info) noexcept
{
	return t_info.get_traits().has_all(info::function_trait::is_member | info::function_trait::is_constructor | info::function_trait::can_be_converter | info::function_trait::should_be_converter);
}

//! @brief Determine whether a function is a conversion operator or not.
//! @param t_info The function info to check.
//! @return true if it's a conversion operator; false otherwise.
static bool is_conversion_operator(info::function_info const& t_info) noexcept
{
	return (t_info.get_traits() & (info::function_trait::is_member | info::function_trait::is_constructor | info::function_trait::can_be_converter | info::function_trait::should_be_converter)) == (info::function_trait::is_member | info::function_trait::can_be_converter | info::function_trait::should_be_converter);
}

}
