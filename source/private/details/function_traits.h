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
class FunctionInfo;
}

namespace km::rtti::detail_rtti
{
//! @brief Determine whether a function is a global function or not.
//! @param t_info The function info to check.
//! @return true if t_pInfo is a global function; false otherwise.
static bool isGlobal(info::FunctionInfo const& t_info);

//! @brief Determine whether a function is a member function or not.
//! @param t_info The function info to check.
//! @return true if t_pInfo is a member function; false otherwise.
static bool isMember(info::FunctionInfo const& t_info);

//! @brief Determine whether a function is a static member function or not.
//! @param t_info The function info to check.
//! @return true if t_pInfo is a static member function; false otherwise.
static bool isStaticMember(info::FunctionInfo const& t_info);

//! @brief Determine whether a function is a non-static member function or not.
//! @param t_info The function info to check.
//! @return true if t_pInfo is a non-static member function; false otherwise.
static bool isNonStaticMember(info::FunctionInfo const& t_info);

//! @brief Determine whether a function is a const member function or not.
//! @param t_info The function info to check.
//! @return true if t_pInfo is a const member function; false otherwise.
static bool isConst(info::FunctionInfo const& t_info);

//! @brief Determine whether a function is a volatile member function or not.
//! @param t_info The function info to check.
//! @return true if t_pInfo is a volatile member function; false otherwise.
static bool isVolatile(info::FunctionInfo const& t_info);

//! @brief Determine whether a function is a constructor function or not.
//! A function is a constructor if it's a static member function whose return type is not cvr-qualified and it's the same as the owning type.
//! @param t_info The function info to check.
//! @return true if t_pInfo is a constructor function; false otherwise.
static bool isConstructor(info::FunctionInfo const& t_info);

//! @brief Determine whether a function can be a converting constructor function or not.
//! A function is a potential converting constructor if it's a constructor and it has only one argument whose type is different than the owning type.
//! @param t_info The function info to check.
//! @return true if t_pInfo can be a converting constructor function; false otherwise.
static bool canBeConvertingConstructor(info::FunctionInfo const& t_info);

//! @brief Determine whether a function is a converting constructor function or not.
//! A function is a converting constructor if it's a potential converting constructor and it has been marked explicitly as a converter.
//! @param t_info The function info to check.
//! @return true if t_pInfo is a converting constructor function; false otherwise.
static bool isConvertingConstructor(info::FunctionInfo const& t_info);

//! @brief Determine whether a function can be a conversion operator or not.
//! A function is a potential conversion operator if it's a non-static member function without arguments that returns an object of non-cvr-qualified type different than the owning type.
//! @param t_info The function info to check.
//! @return true if t_pInfo can be a conversion operator; false otherwise.
static bool canBeConversionOperator(info::FunctionInfo const& t_info);

//! @brief Determine whether a function is a conversion operator or not.
//! A function is a conversion operator if it's a potential conversion operator and it has been marked explicitly as a converter.
//! @param t_info The function info to check.
//! @return true if t_pInfo is a conversion operator; false otherwise.
static bool isConversionOperator(info::FunctionInfo const& t_info);
}

#include "function_traits.inl"
