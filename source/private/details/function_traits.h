//!
//! @file   details/function_traits.h
//! @author KanjiMachine
//! @brief  Function traits helpers.
//!

#pragma once

// C++
#include <new>

namespace km::rtti::info
{
class function_info;
}

namespace km::rtti::function_helpers
{

//! @brief Determine whether a function is a global function or not.
//! @param t_info The function info to check.
//! @return true if t_info is a global function; false otherwise.
static bool is_global(info::function_info const& t_info);

//! @brief Determine whether a function is a member function or not.
//! @param t_info The function info to check.
//! @return true if t_info is a member function; false otherwise.
static bool is_member(info::function_info const& t_info);

//! @brief Determine whether a function is a static member function or not.
//! @param t_info The function info to check.
//! @return true if t_info is a static member function; false otherwise.
static bool is_static_member(info::function_info const& t_info);

//! @brief Determine whether a function is a non-static member function or not.
//! @param t_info The function info to check.
//! @return true if t_info is a non-static member function; false otherwise.
static bool is_non_static_member(info::function_info const& t_info);

//! @brief Determine whether a function is a const member function or not.
//! @param t_info The function info to check.
//! @return true if t_info is a const member function; false otherwise.
static bool is_const_member(info::function_info const& t_info);

//! @brief Determine whether a function is a volatile member function or not.
//! @param t_info The function info to check.
//! @return true if t_info is a volatile member function; false otherwise.
static bool is_volatile_member(info::function_info const& t_info);

//! @brief Determine whether a function is a constructor function or not.
//! A function is a constructor if it's a static member function whose return type is not cvr-qualified and it's the same as the owning type.
//! @param t_info The function info to check.
//! @return true if t_info is a constructor function; false otherwise.
static bool is_constructor(info::function_info const& t_info);

//! @brief Determine whether a function may be a converting constructor function or not.
//! A function is a potential converting constructor if it's a constructor and it has only one argument whose type is different than the owning type.
//! @param t_info The function info to check.
//! @return true if t_info can be a converting constructor function; false otherwise.
static bool may_be_converting_constructor(info::function_info const& t_info);

//! @brief Determine whether a function is a converting constructor function or not.
//! A function is a converting constructor if it's a potential converting constructor and it has been marked explicitly as a converter.
//! @param t_info The function info to check.
//! @return true if t_info is a converting constructor function; false otherwise.
static bool is_converting_constructor(info::function_info const& t_info);

//! @brief Determine whether a function can be a conversion operator or not.
//! A function is a potential conversion operator if it's a non-static member function without arguments that returns an object of non-cvr-qualified type different than the owning type.
//! @param t_info The function info to check.
//! @return true if t_info can be a conversion operator; false otherwise.
static bool may_be_conversion_operator(info::function_info const& t_info);

//! @brief Determine whether a function is a conversion operator or not.
//! A function is a conversion operator if it's a potential conversion operator and it has been marked explicitly as a converter.
//! @param t_info The function info to check.
//! @return true if t_info is a conversion operator; false otherwise.
static bool is_conversion_operator(info::function_info const& t_info);

}

#include "function_traits.inl"
