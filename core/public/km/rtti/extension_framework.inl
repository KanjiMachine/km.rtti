//!
//! @file   km/rtti/extension_framework.inl
//! @author KanjiMachine
//! @brief  Framework for extending info for types/variables/functions.
//!

#pragma once

#include "extension_framework.h"

#include "system.h"

#define KM_RTTI_EXTEND_NATIVE_TYPE_(T_COUNTER, T_TYPE, T_EXTENDER_ARG_NAME) \
	static void KM_JOIN(km_rtti_extender_function_, T_COUNTER)(km::rtti::extensions::native_type_info_extender<T_TYPE>); \
	static km::rtti::detail_rtti::type_extender_node<T_TYPE> KM_JOIN(km_rtti_extender_node_, T_COUNTER)( \
		[] \
		{ \
			KM_JOIN(km_rtti_extender_function_, T_COUNTER)(km::rtti::extensions::native_type_info_extender<T_TYPE>{ km::rtti::this_module::get_token() }); \
		}); \
	void KM_JOIN(km_rtti_extender_function_, T_COUNTER)(km::rtti::extensions::native_type_info_extender<T_TYPE> T_EXTENDER_ARG_NAME)

#define KM_RTTI_EXTEND_NATIVE_VARIABLE_(T_COUNTER, T_VARIABLE, T_EXTENDER_ARG_NAME) \
	static void KM_JOIN(km_rtti_extender_function_, T_COUNTER)(km::rtti::extensions::native_variable_info_extender<std::addressof(T_VARIABLE)>); \
	static km::rtti::detail_rtti::variable_extender_node<std::addressof(T_VARIABLE)> KM_JOIN(km_rtti_extender_node_, T_COUNTER)( \
		[] \
		{ \
			KM_JOIN(km_rtti_extender_function_, T_COUNTER)(km::rtti::extensions::native_variable_info_extender<std::addressof(T_VARIABLE)>{ km::rtti::this_module::get_token() }); \
		}); \
	void KM_JOIN(km_rtti_extender_function_, T_COUNTER)(km::rtti::extensions::native_variable_info_extender<std::addressof(T_VARIABLE)> T_EXTENDER_ARG_NAME)

#define KM_RTTI_EXTEND_NATIVE_FUNCTION_(T_COUNTER, T_FUNCTION, T_EXTENDER_ARG_NAME) \
	static void KM_JOIN(km_rtti_extender_function_, T_COUNTER)(km::rtti::extensions::native_function_info_extender<std::addressof(T_FUNCTION)>); \
	static km::rtti::detail_rtti::function_extender_node<std::addressof(T_FUNCTION)> KM_JOIN(km_rtti_extender_node_, T_COUNTER)( \
		[] \
		{ \
			KM_JOIN(km_rtti_extender_function_, T_COUNTER)(km::rtti::extensions::native_function_info_extender<std::addressof(T_FUNCTION)>{ km::rtti::this_module::get_token() }); \
		}); \
	void KM_JOIN(km_rtti_extender_function_, T_COUNTER)(km::rtti::extensions::native_function_info_extender<std::addressof(T_FUNCTION)> T_EXTENDER_ARG_NAME)

namespace km::rtti::this_module
{

KM_MODULE_LOCAL inline extensions::token const& get_token()
{
	static extensions::token module_token;
	return module_token;
}

}
